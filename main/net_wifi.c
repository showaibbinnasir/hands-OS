// Wi-Fi through the ESP32-C6. One worker task owns every call so the UI never waits on the radio.
#include "internal.h"
#include <string.h>
#include <stdlib.h>
#include "esp_event.h"
#include "esp_hosted.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"

static const char *TAG = "wifi";
typedef struct { char ssid[33], pass[65]; } net_t;
#define NSAVE 8
static net_t saved[NSAVE];
static wifi_info_t W = { .rev = 1 };
static SemaphoreHandle_t mx;
static QueueHandle_t q;
enum { C_ON, C_OFF, C_SCAN, C_SCANNED, C_JOIN, C_LEAVE, C_FORGET, C_GOTIP, C_LOST };
typedef struct { uint8_t c, reason, has_pass; net_t n; } cmd_t;
static net_t want;
static bool asked, autoj, up, joining;
static int tries;
static int64_t t_join;
#define LOCK xSemaphoreTake(mx, portMAX_DELAY)
#define UNLOCK xSemaphoreGive(mx)

static void state(int s) { LOCK; W.state = s; if (s != NET_CONNECTED && s != NET_CONNECTING) W.ssid[0] = W.ip[0] = 0; W.rev++; UNLOCK; }
static int find(const char *ssid) { for (int i = 0; i < NSAVE; i++) if (saved[i].ssid[0] && !strcmp(saved[i].ssid, ssid)) return i; return -1; }
static void marks(void) { LOCK; for (int i = 0; i < W.n; i++) W.ap[i].saved = find(W.ap[i].ssid) >= 0; W.rev++; UNLOCK; }
static void remember(const net_t *n)          // newest first
{
    int i = find(n->ssid);
    if (i == 0 && !strcmp(saved[0].pass, n->pass)) return;
    if (i < 0) i = NSAVE - 1;
    memmove(&saved[1], &saved[0], i * sizeof(net_t));
    saved[0] = *n;
    nv_set("nets", saved, sizeof saved);
    marks();
}
static void post(cmd_t *c) { xQueueSend(q, c, 0); }
static void on_wifi(void *a, esp_event_base_t b, int32_t id, void *d)
{
    cmd_t c = {0};
    if (id == WIFI_EVENT_SCAN_DONE) { c.c = C_SCANNED; post(&c); }
    if (id == WIFI_EVENT_STA_DISCONNECTED) { c.c = C_LOST; c.reason = ((wifi_event_sta_disconnected_t *)d)->reason; post(&c); }
}
static void on_ip(void *a, esp_event_base_t b, int32_t id, void *d)
{
    ip_event_got_ip_t *e = d; cmd_t c = { .c = C_GOTIP };
    LOCK; snprintf(W.ip, sizeof W.ip, IPSTR, IP2STR(&e->ip_info.ip)); UNLOCK;
    post(&c);
}
char radio_ver[24];
bool radio_link(void)
{
    static SemaphoreHandle_t once; static bool ok;
    static portMUX_TYPE m = portMUX_INITIALIZER_UNLOCKED;
    portENTER_CRITICAL(&m); bool mk = !once; static StaticSemaphore_t s; if (mk) once = xSemaphoreCreateMutexStatic(&s); portEXIT_CRITICAL(&m);
    xSemaphoreTake(once, portMAX_DELAY);
    if (!ok) {
        ok = esp_hosted_connect_to_slave() == 0;
        esp_hosted_coprocessor_fwver_t v;
        if (ok) {
            if (esp_hosted_get_coprocessor_fwversion(&v) == ESP_OK) snprintf(radio_ver, sizeof radio_ver, "%u.%u.%u", (unsigned)v.major1, (unsigned)v.minor1, (unsigned)v.patch1);
            else strcpy(radio_ver, "Factory");
        }
        ESP_LOGI(TAG, "wireless chip: %s", ok ? radio_ver : "no answer");
    }
    xSemaphoreGive(once);
    return ok;
}
static bool start(void)
{
    static bool inited;
    if (!inited) {
        if (!radio_link()) return false;
        esp_netif_create_default_wifi_sta();
        wifi_init_config_t c = WIFI_INIT_CONFIG_DEFAULT();
        esp_err_t e = esp_wifi_init(&c);
        if (e) { ESP_LOGE(TAG, "init: %s", esp_err_to_name(e)); return false; }
        esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi, NULL);
        esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_ip, NULL);
        esp_wifi_set_storage(WIFI_STORAGE_RAM);
        esp_wifi_set_mode(WIFI_MODE_STA);
        inited = true;
    }
    esp_err_t e = esp_wifi_start();
    if (e) ESP_LOGE(TAG, "start: %s", esp_err_to_name(e));
    return e == ESP_OK;
}
static void scan(void)
{
    if (joining) { LOCK; W.scanning = 0; W.rev++; UNLOCK; return; }
    wifi_scan_config_t s = { .show_hidden = false };
    esp_err_t e = esp_wifi_scan_start(&s, false);
    LOCK; W.scanning = e == ESP_OK; W.rev++; UNLOCK;
    if (e) ESP_LOGW(TAG, "scan: %s", esp_err_to_name(e));
}
static void dial(void)
{
    wifi_config_t c = {0};
    memcpy(c.sta.ssid, want.ssid, strnlen(want.ssid, 32));
    memcpy(c.sta.password, want.pass, strnlen(want.pass, 64));
    c.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    c.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    c.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    c.sta.pmf_cfg.capable = true;
    esp_wifi_set_config(WIFI_IF_STA, &c);
    esp_err_t e = esp_wifi_connect();
    if (e) ESP_LOGW(TAG, "connect: %s", esp_err_to_name(e));
}
static void join(const net_t *n, bool user)
{
    want = *n; asked = user; tries = 0; joining = false;
    bool was; LOCK; was = W.state == NET_CONNECTED || W.state == NET_CONNECTING; UNLOCK;
    if (was) { esp_wifi_disconnect(); vTaskDelay(pdMS_TO_TICKS(250)); cmd_t x; while (xQueuePeek(q, &x, 0) && x.c == C_LOST) xQueueReceive(q, &x, 0); }
    esp_wifi_scan_stop();
    joining = true; autoj = true; t_join = esp_timer_get_time();
    LOCK; strlcpy(W.ssid, want.ssid, sizeof W.ssid); W.scanning = 0; W.state = NET_CONNECTING; W.rev++; UNLOCK;
    dial();
}
static void fail(const char *msg)
{
    joining = false;
    esp_wifi_disconnect();
    state(NET_ON);
    if (asked) ev_push(EV_WIFI_FAIL, 0, want.ssid, msg);
    asked = false;
}
static int cmp(const void *a, const void *b) { return ((const ap_t *)b)->rssi - ((const ap_t *)a)->rssi; }
static void scanned(void)
{
    uint16_t n = 0;
    esp_wifi_scan_get_ap_num(&n);
    if (n > 40) n = 40;
    wifi_ap_record_t *r = calloc(n ? n : 1, sizeof *r);
    if (r) esp_wifi_scan_get_ap_records(&n, r); else n = 0;
    LOCK;
    W.n = 0;
    for (int i = 0; i < n && W.n < AP_MAX; i++) {
        const char *s = (char *)r[i].ssid; int k;
        if (!s[0]) continue;
        for (k = 0; k < W.n; k++) if (!strcmp(W.ap[k].ssid, s)) break;
        if (k < W.n) { if (r[i].rssi > W.ap[k].rssi) W.ap[k].rssi = r[i].rssi; continue; }
        ap_t *a = &W.ap[W.n++];
        strlcpy(a->ssid, s, sizeof a->ssid);
        a->rssi = r[i].rssi; a->secure = r[i].authmode != WIFI_AUTH_OPEN && r[i].authmode != WIFI_AUTH_OWE; a->saved = find(s) >= 0;
    }
    qsort(W.ap, W.n, sizeof(ap_t), cmp);
    W.scanning = 0; W.rev++;
    ESP_LOGI(TAG, "%d networks found", W.n);
    int st = W.state; char best[33] = "";
    for (int i = 0; i < W.n; i++) if (W.ap[i].saved) { strcpy(best, W.ap[i].ssid); break; }
    UNLOCK;
    free(r);
    if (st == NET_ON && autoj && best[0]) join(&saved[find(best)], false);
}
static void lost(uint8_t r)
{
    ESP_LOGI(TAG, "disconnected, reason %u", r);
    int st; LOCK; st = W.state; UNLOCK;
    if (st == NET_OFF || (!joining && st != NET_CONNECTED)) return;
    if (!joining) { asked = false; joining = true; tries = -8; t_join = esp_timer_get_time(); state(NET_CONNECTING); LOCK; strlcpy(W.ssid, want.ssid, sizeof W.ssid); W.rev++; UNLOCK; }   // dropped: quietly try to come back
    bool auth = r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || r == WIFI_REASON_HANDSHAKE_TIMEOUT || r == WIFI_REASON_AUTH_FAIL || r == WIFI_REASON_MIC_FAILURE || r == WIFI_REASON_802_1X_AUTH_FAILED;
    if (++tries < (auth ? 2 : 3)) { vTaskDelay(pdMS_TO_TICKS(tries < 0 ? 1500 : 300)); dial(); return; }
    fail(auth || r == WIFI_REASON_AUTH_EXPIRE ? "The password isn't right. Check it and try again."
         : r == WIFI_REASON_NO_AP_FOUND ? "The network can't be found. Move closer to the router and try again."
         : r == WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY || r == WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD ? "This network uses a security type the device doesn't support."
         : "The router didn't accept the connection. Try again in a moment.");
}
static void worker(void *a)
{
    cmd_t c;
    for (;;) {
        if (!xQueueReceive(q, &c, pdMS_TO_TICKS(3000))) {
            int st; LOCK; st = W.state; UNLOCK;
            if (joining && esp_timer_get_time() - t_join > 25000000) { fail("The network took too long to answer. Try again."); continue; }
            if (st == NET_CONNECTED) { wifi_ap_record_t r; if (esp_wifi_sta_get_ap_info(&r) == ESP_OK) { LOCK; W.rssi = r.rssi; UNLOCK; } }
            static int idle;
            if (st == NET_ON && autoj && saved[0].ssid[0] && ++idle % 10 == 0) scan();      // look for a known network every 30 s
            continue;
        }
        switch (c.c) {
        case C_ON:
            if (up) break;
            state(NET_STARTING);
            up = start();
            autoj = true;
            state(up ? NET_ON : NET_UNAVAILABLE);
            if (up) scan();
            break;
        case C_OFF:
            joining = asked = autoj = false;
            if (up) { state(NET_OFF); esp_wifi_disconnect(); esp_wifi_stop(); up = false; }
            LOCK; W.n = 0; W.scanning = 0; W.state = NET_OFF; W.ssid[0] = 0; W.rev++; UNLOCK;
            break;
        case C_SCAN: if (up) scan(); else { LOCK; W.scanning = 0; W.rev++; UNLOCK; } break;
        case C_SCANNED: scanned(); break;
        case C_JOIN:
            if (!up) break;
            if (!c.has_pass) { int i = find(c.n.ssid); if (i >= 0) strcpy(c.n.pass, saved[i].pass); }
            join(&c.n, true);
            break;
        case C_LEAVE: joining = asked = autoj = false; esp_wifi_disconnect(); state(NET_ON); break;
        case C_FORGET: {
            int i = find(c.n.ssid);
            if (i >= 0) { memmove(&saved[i], &saved[i + 1], (NSAVE - 1 - i) * sizeof(net_t)); memset(&saved[NSAVE - 1], 0, sizeof(net_t)); nv_set("nets", saved, sizeof saved); marks(); }
            break; }
        case C_GOTIP:
            joining = false;
            remember(&want);
            { wifi_ap_record_t r; int s = esp_wifi_sta_get_ap_info(&r) == ESP_OK ? r.rssi : -60; LOCK; W.rssi = s; strlcpy(W.ssid, want.ssid, sizeof W.ssid); W.state = NET_CONNECTED; W.rev++; UNLOCK; }
            clock_begin();
            if (asked) ev_push(EV_WIFI_OK, 0, want.ssid, NULL);
            asked = false;
            break;
        case C_LOST: lost(c.reason); break;
        }
    }
}
void wifi_begin(void)
{
    mx = xSemaphoreCreateMutex();
    q = xQueueCreate(16, sizeof(cmd_t));
    nv_get("nets", saved, sizeof saved);
    esp_netif_init();
    esp_event_loop_create_default();
    xTaskCreate(worker, "wifi", 6144, NULL, 4, NULL);
    if (cfg.wifi_on) plat_wifi_enable(true);
}
void plat_wifi_get(wifi_info_t *o) { if (!mx) { memset(o, 0, sizeof *o); return; } LOCK; *o = W; UNLOCK; }
void plat_wifi_enable(bool on)
{
    cmd_t c = { .c = on ? C_ON : C_OFF };
    if (cfg.wifi_on != on) { cfg.wifi_on = on; plat_cfg_save(); }
    LOCK; if (on && (W.state == NET_OFF || W.state == NET_UNAVAILABLE)) W.state = NET_STARTING; if (!on) W.state = NET_OFF; W.rev++; UNLOCK;
    post(&c);
}
void plat_wifi_scan(void) { cmd_t c = { .c = C_SCAN }; LOCK; bool go = !W.scanning; W.scanning = 1; W.rev++; UNLOCK; if (go) post(&c); }
void plat_wifi_connect(const char *s, const char *p)
{
    cmd_t c = { .c = C_JOIN, .has_pass = p != NULL };
    strlcpy(c.n.ssid, s, sizeof c.n.ssid); if (p) strlcpy(c.n.pass, p, sizeof c.n.pass);
    post(&c);
}
void plat_wifi_disconnect(void) { cmd_t c = { .c = C_LEAVE }; post(&c); }
void plat_wifi_forget(const char *s) { cmd_t c = { .c = C_FORGET }; strlcpy(c.n.ssid, s, sizeof c.n.ssid); post(&c); }
