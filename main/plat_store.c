// The board's side of the App Store: downloads from GitHub and a worker that may wait for the network.
#include "apps/store.h"
#include "internal.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/idf_additions.h"
#include "freertos/queue.h"
#include <stdio.h>
#include <string.h>
static const char *TAG = "store";
typedef struct { uint8_t *b; size_t n, max, expect; volatile uint8_t *pct; volatile bool *stop; } get_t;
static esp_err_t collect(esp_http_client_event_t *e)
{
    get_t *g = e->user_data;
    if (g->stop && *g->stop) return ESP_FAIL;
    if (e->event_id == HTTP_EVENT_ON_DATA && esp_http_client_get_status_code(e->client) == 200) {
        size_t k = e->data_len; if (k > g->max - g->n) { g->n = g->max + 1; return ESP_FAIL; }
        memcpy(g->b + g->n, e->data, k); g->n += k;
        if (g->pct && g->expect) *g->pct = g->n >= g->expect ? 100 : g->n * 100 / g->expect;
    }
    return ESP_OK;
}
bool plat_fetch(const char *file, uint8_t *out, size_t max, size_t *n, size_t expect, volatile uint8_t *pct, volatile bool *stop)
{
    char url[160]; snprintf(url, sizeof url, "%s%s", STORE_URL, file); get_t g = { out, 0, max, expect, pct, stop }; bool ok = false;
    esp_http_client_config_t h = { .url = url, .crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 12000, .event_handler = collect, .user_data = &g, .buffer_size = 4096, .buffer_size_tx = 1024, .user_agent = "hands-OS" };
    for (int k = 0; k < 2 && !ok && !(stop && *stop); k++) {           // a second try helps on weak Wi-Fi
        g.n = 0; esp_http_client_handle_t c = esp_http_client_init(&h); if (!c) return false;
        esp_err_t e = esp_http_client_perform(c); int st = esp_http_client_get_status_code(c); esp_http_client_cleanup(c);
        ok = e == ESP_OK && st == 200 && g.n <= max && !(stop && *stop);
        ESP_LOGI(TAG, "%s: %s, status %d, %d bytes, fast memory %d KB", file, esp_err_to_name(e), st, (int)g.n, (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024);
        if (st == 404) break;
    }
    *n = g.n; return ok;
}
bool plat_online(void) { IN_BIG static wifi_info_t w; plat_wifi_get(&w); return w.state == NET_CONNECTED; }
uint32_t plat_ticks(void) { return esp_timer_get_time() / 1000; }
uint32_t plat_dice(void) { return esp_random(); }
void plat_app_log(const char *s) { ESP_LOGI("app", "%s", s); }
typedef struct { void (*fn)(void *); void *arg; } job_t; static QueueHandle_t jobs;
static void net_task(void *a) { job_t j; for (;;) if (xQueueReceive(jobs, &j, portMAX_DELAY)) j.fn(j.arg); }
void plat_net_work(void (*fn)(void *), void *arg)
{
    if (!jobs) { jobs = xQueueCreate(12, sizeof(job_t)); if (!jobs || xTaskCreatePinnedToCoreWithCaps(net_task, "store", 24576, NULL, 3, NULL, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) != pdPASS) { ESP_LOGE(TAG, "no memory"); return; } }
    job_t j = { fn, arg }; xQueueSend(jobs, &j, 0);
}
