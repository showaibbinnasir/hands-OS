// Settings storage, backlight, clock, system details and over-the-air updates.
#include "internal.h"
#include "sdkconfig.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "bsp/esp-bsp.h"
#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_crt_bundle.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "nvs.h"

static const char *TAG = "sys";
static QueueHandle_t evq;
static esp_timer_handle_t save_t;
static void upd_poll(void *a);

bool nv_get(const char *key, void *p, size_t n)
{
    nvs_handle_t h; size_t l = n;
    if (nvs_open("os", NVS_READONLY, &h)) return false;
    esp_err_t e = nvs_get_blob(h, key, p, &l);
    nvs_close(h);
    return e == ESP_OK && l == n;
}
void nv_set(const char *key, const void *p, size_t n)
{
    nvs_handle_t h;
    if (nvs_open("os", NVS_READWRITE, &h)) return;
    if (nvs_set_blob(h, key, p, n) == ESP_OK) nvs_commit(h);
    nvs_close(h);
}
static void save_now(void *a) { nv_set("cfg", &cfg, sizeof cfg); }
void plat_cfg_save(void) { esp_timer_stop(save_t); esp_timer_start_once(save_t, 400000); }
void ev_push(uint8_t type, uint32_t num, const char *who, const char *msg)
{
    plat_ev_t e = { .type = type, .num = num };
    if (who) strlcpy(e.who, who, sizeof e.who);
    if (msg) strlcpy(e.msg, msg, sizeof e.msg);
    xQueueSend(evq, &e, 0);
}
bool plat_poll(plat_ev_t *e) { return xQueueReceive(evq, e, 0) == pdTRUE; }
void plat_brightness(int pct) { bsp_display_brightness_set(pct); }
void plat_restart(void) { save_now(NULL); plat_brightness(0); esp_restart(); }
void plat_begin(void)
{
    evq = xQueueCreate(12, sizeof(plat_ev_t));
    const esp_timer_create_args_t a = { .callback = save_now, .name = "save" };
    esp_timer_create(&a, &save_t);
    const esp_timer_create_args_t p = { .callback = upd_poll, .name = "upd" };
    static esp_timer_handle_t pt;
    esp_timer_create(&p, &pt); esp_timer_start_periodic(pt, 30000000);
    cfg_t c = cfg; size_t l = sizeof c; nvs_handle_t h;      // an older version may have saved fewer settings: the rest keep their defaults
    if (!nvs_open("os", NVS_READONLY, &h)) { if (nvs_get_blob(h, "cfg", &c, &l) == ESP_OK && c.ver == cfg.ver) cfg = c; nvs_close(h); }
    if (cfg.brightness < 5) cfg.brightness = 5;
    setenv("TZ", CONFIG_OS_TIMEZONE, 1); tzset();
}

/* ---- clock ---- */
void clock_begin(void)
{
    static bool on;
    if (on) return;
    on = true;
    esp_sntp_config_t c = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    esp_netif_sntp_init(&c);
}
bool plat_time(struct tm *o)
{
    time_t t = time(NULL);
    localtime_r(&t, o);
    return t > 1735689600;      // anything before 2025 means it hasn't been set
}

/* ---- about ---- */
void plat_sys_get(sys_info_t *o)
{
    memset(o, 0, sizeof *o);
    esp_chip_info_t c; esp_chip_info(&c);
    uint32_t f = 0; esp_flash_get_size(NULL, &f);
    strlcpy(o->radio, radio_ver[0] ? radio_ver : "Not available", sizeof o->radio);
    strlcpy(o->idf, esp_get_idf_version(), sizeof o->idf);
    snprintf(o->chip, sizeof o->chip, "ESP32-P4 v%d.%d", c.revision / 100, c.revision % 100);
    const esp_app_desc_t *d = esp_app_get_description();
    strlcpy(o->built, d->date, sizeof o->built);
    o->free_kb = heap_caps_get_free_size(MALLOC_CAP_DEFAULT) / 1024;
    o->flash_mb = f >> 20;
    o->uptime_s = esp_timer_get_time() / 1000000;
}

/* ---- updates: a small JSON file says which version is newest and where it is ----
   { "version": "1.1.0", "url": "https://.../hands-os.bin", "notes": "What is new" }     */
#define HTTP_BUF 4096                // GitHub redirects to very long addresses
static upd_info_t U; static char u_url[256];
static volatile bool u_busy, u_quiet; static bool u_told;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static void u_set(int st, int pct, const char *msg)
{
    portENTER_CRITICAL(&mux);
    U.state = st; U.pct = pct;
    if (msg) strlcpy(U.msg, msg, sizeof U.msg);
    portEXIT_CRITICAL(&mux);
}
void plat_upd_get(upd_info_t *o) { portENTER_CRITICAL(&mux); *o = U; portEXIT_CRITICAL(&mux); }
static bool field(const char *j, const char *k, char *out, size_t n)
{
    char q[24]; snprintf(q, sizeof q, "\"%s\"", k);
    const char *p = strstr(j, q);
    if (!p || !(p = strchr(p + strlen(q), ':')) || !(p = strchr(p, '"'))) return false;
    const char *e = strchr(++p, '"');
    if (!e || (size_t)(e - p) >= n) return false;
    memcpy(out, p, e - p); out[e - p] = 0;
    return true;
}
static int vnum(const char *s) { int a = 0, b = 0, c = 0; sscanf(s, "%d.%d.%d", &a, &b, &c); return a * 1000000 + b * 1000 + c; }
#define MIN_LEN(a, b) ((size_t)(a) < (size_t)(b) ? (size_t)(a) : (size_t)(b))
static esp_err_t collect(esp_http_client_event_t *e)      // keeps the final answer, not the redirects before it
{
    char *b = e->user_data;
    if (e->event_id == HTTP_EVENT_ON_DATA && esp_http_client_get_status_code(e->client) == 200) {
        size_t n = strlen(b), k = MIN_LEN(e->data_len, 2047 - n);
        memcpy(b + n, e->data, k); b[n + k] = 0;
    }
    return ESP_OK;
}
static bool online(void) { wifi_info_t w; plat_wifi_get(&w); return w.state == NET_CONNECTED; }
static int64_t u_next = 0;
static void check_task(void *a)
{
    char *b = calloc(1, 2048), v[16] = "", notes[96] = "";
    esp_http_client_config_t h = { .url = OS_UPDATE_URL, .crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 10000,
        .event_handler = collect, .user_data = b, .buffer_size = HTTP_BUF, .buffer_size_tx = HTTP_BUF, .user_agent = "hands-OS" };
    esp_http_client_handle_t c = b ? esp_http_client_init(&h) : NULL;
    bool ok = false, none = false;
    if (c) {
        esp_err_t e = esp_http_client_perform(c);
        int st = esp_http_client_get_status_code(c);
        ok = e == ESP_OK && st == 200 && field(b, "version", v, sizeof v) && field(b, "url", u_url, sizeof u_url) && !strncmp(u_url, "https://", 8);
        none = e == ESP_OK && st == 404;
        if (ok) field(b, "notes", notes, sizeof notes);
        ESP_LOGI(TAG, "update check: %s, status %d, newest %s, fast memory %d KB (lowest %d)", esp_err_to_name(e), st, ok ? v : "?",
            (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024, (int)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024);
        esp_http_client_cleanup(c);
    }
    free(b);
    u_next = esp_timer_get_time() + (ok ? 6 * 3600 : 15 * 60) * 1000000LL;
    if (!ok) u_set(u_quiet ? UPD_IDLE : UPD_ERROR, 0, none ? "No update has been published yet. Try again later." : "Couldn't reach the update server. Try again later.");
    else if (vnum(v) <= vnum(OS_VERSION)) u_set(u_quiet ? UPD_IDLE : UPD_CURRENT, 0, "");
    else {
        portENTER_CRITICAL(&mux); strlcpy(U.ver, v, sizeof U.ver); portEXIT_CRITICAL(&mux);
        u_set(UPD_AVAILABLE, 0, notes);
        if (u_quiet && !u_told) ev_push(EV_UPDATE, 0, v, notes);
        u_told = true;
    }
    u_busy = false;
    vTaskDelete(NULL);
}
static void check(bool quiet)
{
    if (u_busy) { if (!quiet) { u_quiet = false; u_set(UPD_CHECKING, 0, NULL); } return; }
    u_busy = true; u_quiet = quiet;
    if (!quiet) u_set(UPD_CHECKING, 0, NULL);
    if (xTaskCreate(check_task, "upd", 8192, NULL, 3, NULL) == pdPASS) return;
    u_busy = false;
    if (!quiet) u_set(UPD_ERROR, 0, "Not enough memory to check. Restart and try again.");
}
void plat_upd_check(void)
{
    if (!online()) { u_set(UPD_ERROR, 0, "Connect to Wi-Fi to check for updates."); return; }
    check(false);
}
static void upd_poll(void *a)       // every 30 s: is it time to look by ourselves?
{
    if ((U.state == UPD_IDLE || U.state == UPD_CURRENT || U.state == UPD_ERROR) && esp_timer_get_time() > u_next && online()) check(true);
}
static void ota_task(void *a)
{
    esp_http_client_config_t h = { .url = u_url, .crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 15000, .keep_alive_enable = true,
        .buffer_size = HTTP_BUF, .buffer_size_tx = HTTP_BUF, .user_agent = "hands-OS" };
    esp_https_ota_config_t c = { .http_config = &h };
    esp_https_ota_handle_t o = NULL;
    esp_err_t e = esp_https_ota_begin(&c, &o);
    if (e == ESP_OK) {
        esp_app_desc_t d;                      // refuse anything that isn't this project
        e = esp_https_ota_get_img_desc(o, &d);
        if (e == ESP_OK && strcmp(d.project_name, esp_app_get_description()->project_name)) e = ESP_ERR_INVALID_VERSION;
        if (e != ESP_OK) { esp_https_ota_abort(o); goto end; }
        int size = esp_https_ota_get_image_size(o);
        while ((e = esp_https_ota_perform(o)) == ESP_ERR_HTTPS_OTA_IN_PROGRESS)
            if (size > 0) u_set(UPD_DOWNLOADING, (int)((int64_t)esp_https_ota_get_image_len_read(o) * 100 / size), NULL);
        if (e == ESP_OK && esp_https_ota_is_complete_data_received(o)) e = esp_https_ota_finish(o);
        else { esp_https_ota_abort(o); if (e == ESP_OK) e = ESP_FAIL; }
    }
end:
    ESP_LOGI(TAG, "update: %s, fast memory %d KB (lowest %d)", esp_err_to_name(e), (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024, (int)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024);
    if (e == ESP_OK) u_set(UPD_READY, 100, NULL);
    else u_set(UPD_ERROR, 0, "The download didn't finish. Nothing was changed.");
    vTaskDelete(NULL);
}
void plat_upd_install(void)
{
    u_set(UPD_DOWNLOADING, 0, NULL);
    if (xTaskCreate(ota_task, "ota", 8192, NULL, 3, NULL) != pdPASS) u_set(UPD_ERROR, 0, "Not enough memory to update. Restart and try again.");
}
