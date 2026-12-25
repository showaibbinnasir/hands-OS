// Weather on the board: fetches forecasts, remembers places, and draws the living scene in the background.
#include "internal.h"
#include "weather/wx.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/semphr.h"
#include "freertos/idf_additions.h"

static const char *TAG = "weather";
#define REPLY 16384
static SemaphoreHandle_t mx;
#define LOCK xSemaphoreTake(mx, portMAX_DELAY)
#define UNLOCK xSemaphoreGive(mx)
static wx_t *W; static wx_places_t P = { .ver = 1, .n = 1, .p = { { "London", "England, United Kingdom", 51.5085f, -0.1257f } } };
static wx_place_t found[8]; static int n_found; static uint32_t found_rev;
static char what[48]; static volatile bool busy, searching, again;
static volatile int64_t next_at; static esp_timer_handle_t save_t;

typedef struct { char *b; size_t n; } buf_t;
static esp_err_t collect(esp_http_client_event_t *e)
{
    buf_t *b = e->user_data;
    if (e->event_id == HTTP_EVENT_ON_DATA && esp_http_client_get_status_code(e->client) == 200) {
        size_t k = REPLY - 1 - b->n; if ((size_t)e->data_len < k) k = e->data_len;
        memcpy(b->b + b->n, e->data, k); b->n += k; b->b[b->n] = 0;
    }
    return ESP_OK;
}
static bool get(const char *url, char *out)
{
    buf_t b = { out, 0 }; out[0] = 0;
    esp_http_client_config_t h = { .url = url, .crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 10000, .event_handler = collect, .user_data = &b, .buffer_size = 2048, .buffer_size_tx = 1024, .user_agent = "hands-OS" };
    esp_http_client_handle_t c = esp_http_client_init(&h);
    if (!c) return false;
    esp_err_t e = esp_http_client_perform(c); int st = esp_http_client_get_status_code(c);
    esp_http_client_cleanup(c);
    ESP_LOGI(TAG, "%.40s: %s, status %d, %d bytes, fast memory %d KB", url + 8, esp_err_to_name(e), st, (int)b.n, (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024);
    return e == ESP_OK && st == 200;
}
static bool online(void) { static wifi_info_t w; plat_wifi_get(&w); return w.state == NET_CONNECTED; }
static void net_task(void *a)
{
    char *b = heap_caps_malloc(REPLY, MALLOC_CAP_SPIRAM), *url = heap_caps_malloc(700, MALLOC_CAP_SPIRAM);
    wx_t *n = heap_caps_calloc(1, sizeof *n, MALLOC_CAP_SPIRAM);
    if (b && url && n) for (;;) {
        if (searching) {
            char q[48]; LOCK; strcpy(q, what); UNLOCK;
            wx_search_url(url, 700, q);
            bool ok = get(url, b); wx_place_t *f = heap_caps_calloc(8, sizeof *f, MALLOC_CAP_SPIRAM);
            int k = ok && f ? wx_parse_places(b, f, 8) : -2;
            LOCK;
            if (!strcmp(q, what)) { searching = false; n_found = k; if (k > 0) memcpy(found, f, sizeof found); found_rev++; }
            UNLOCK;
            free(f);
        } else if (again) {
            LOCK; again = false; wx_place_t p = P.p[P.sel]; UNLOCK;
            wx_url(url, 700, &p);
            bool ok = get(url, b) && wx_parse(b, n);
            LOCK;
            if (!again) {
                uint32_t r = W->rev + 1;
                if (ok) { *W = *n; strcpy(W->place, p.name); W->state = WX_OK; W->err[0] = 0; next_at = esp_timer_get_time() + 20 * 60 * 1000000LL; }
                else { W->state = WX_ERROR; strcpy(W->err, "Couldn't get the forecast"); next_at = esp_timer_get_time() + 60 * 1000000LL; }
                W->rev = r;
            }
            UNLOCK;
        } else break;
    }
    free(b); free(url); free(n);
    busy = false;
    vTaskDelete(NULL);
}
static void work(void)
{
    if (busy) return;
    busy = true;
    if (xTaskCreate(net_task, "weather", 8192, NULL, 3, NULL) != pdPASS) { busy = false; next_at = esp_timer_get_time() + 60 * 1000000LL; }
}
static void refresh(void)
{
    LOCK; again = true; W->state = WX_LOADING; W->rev++; UNLOCK;
    work();
}
static void wx_poll(void *a) { if (busy) return; if (searching || again) { if (online()) work(); } else if (esp_timer_get_time() > next_at && online()) refresh(); }
static void save_now(void *a) { static wx_places_t c; LOCK; c = P; UNLOCK; nv_set("places", &c, sizeof c); }
static void save(void) { esp_timer_stop(save_t); esp_timer_start_once(save_t, 300000); }
void weather_begin(void)
{
    W = heap_caps_calloc(1, sizeof *W, MALLOC_CAP_SPIRAM); if (!W) return;
    wx_places_t *c = heap_caps_calloc(1, sizeof *c, MALLOC_CAP_SPIRAM);
    if (c && nv_get("places", c, sizeof *c) && c->ver == 1 && c->n >= 1 && c->n <= WX_PLACES && c->sel < c->n) P = *c;
    free(c);
    const esp_timer_create_args_t s = { .callback = save_now, .name = "places" }, p = { .callback = wx_poll, .name = "weather" };
    static esp_timer_handle_t pt;
    esp_timer_create(&s, &save_t); esp_timer_create(&p, &pt);
    mx = xSemaphoreCreateMutex();
    esp_timer_start_periodic(pt, 3000000);
}
void plat_wx_get(wx_t *o) { if (!mx) { memset(o, 0, sizeof *o); return; } LOCK; *o = *W; UNLOCK; }
void plat_wx_refresh(void)
{
    if (!mx) return;
    if (online()) { refresh(); return; }
    LOCK; W->state = WX_ERROR; strcpy(W->err, "Connect to Wi-Fi for the forecast"); W->rev++; next_at = 0; UNLOCK;
}
void plat_wx_places(wx_places_t *o) { if (!mx) { *o = P; return; } LOCK; *o = P; UNLOCK; }
void plat_wx_select(int i) { if (!mx) return; LOCK; bool ok = i >= 0 && i < P.n; if (ok) { P.sel = i; W->have = false; } UNLOCK; if (ok) { save(); plat_wx_refresh(); } }
void plat_wx_add(const wx_place_t *p)
{
    if (!mx) return;
    LOCK; int i; for (i = 0; i < P.n; i++) if (!strcmp(P.p[i].name, p->name) && !strcmp(P.p[i].region, p->region)) break;
    if (i == P.n) { if (P.n == WX_PLACES) i--; else P.n++; P.p[i] = *p; }
    UNLOCK;
    plat_wx_select(i);
}
void plat_wx_remove(int i)
{
    if (!mx) return;
    LOCK; bool ok = i >= 0 && i < P.n && P.n > 1, cur = i == P.sel;
    if (ok) { memmove(&P.p[i], &P.p[i + 1], sizeof P.p[0] * (P.n - 1 - i)); P.n--; if (P.sel > i || P.sel >= P.n) P.sel--; }
    int s = P.sel; UNLOCK;
    if (ok) { if (cur) plat_wx_select(s); else save(); }
}
void plat_wx_search(const char *w)
{
    if (!mx) return;
    bool on = online();
    LOCK; strlcpy(what, w, sizeof what); n_found = on ? -1 : -2; searching = on; found_rev++; UNLOCK;
    if (on) work();
}
int plat_wx_found(wx_place_t *o, uint32_t *rev) { if (!mx) { *rev = 0; return 0; } LOCK; int n = n_found; if (n > 0 && o) memcpy(o, found, sizeof *o * n); *rev = found_rev; UNLOCK; return n; }

/* ---- the scene: drawn into one picture while the screen shows the other ---- */
static uint16_t *pic[2]; static int back; static volatile bool on_, ready, drop_, bare = true; static SemaphoreHandle_t go;
static bool make(void)
{
    bool ok = scene_init();
    for (int i = 0; i < 2 && ok; i++) if (!pic[i]) ok = (pic[i] = heap_caps_aligned_calloc(64, 1, 800 * 480 * 2, MALLOC_CAP_SPIRAM)) != NULL;
    bare = false;
    return ok;
}
static void scene_task(void *a)             // stays around once started; its stack is in the big memory, unpacking the artwork needs a lot
{
    int64_t t = esp_timer_get_time(), last = 0;
    bool ok = make();
    ESP_LOGI(TAG, "scene artwork: %s in %d ms, %d KB main memory left", ok ? "ready" : "failed", (int)((esp_timer_get_time() - t) / 1000), (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
    int n = 0; int64_t sum = 0, most = 0, since = esp_timer_get_time();
    for (;;) {
        if (drop_) { scene_free(); for (int i = 0; i < 2; i++) { heap_caps_free(pic[i]); pic[i] = NULL; } ready = false; bare = true; drop_ = false; }
        if (on_ && bare) ok = make();
        if (!ok || !on_ || ready) { xSemaphoreTake(go, portMAX_DELAY); if (!on_) last = 0; continue; }
        int64_t s = esp_timer_get_time(); float dt = last ? (s - last) / 1e6f : .033f;
        if (last && s - last < 32000) { vTaskDelay(pdMS_TO_TICKS((33000 - (s - last)) / 1000 + 1)); continue; }
        last = s;
        scene_asked(); scene_step(pic[back], dt);
        __sync_synchronize(); ready = true;
        int64_t d = esp_timer_get_time() - s; sum += d; if (d > most) most = d;
        if (++n == 150) { int64_t w = esp_timer_get_time() - since; ESP_LOGI(TAG, "scene: %d fps, %d ms a picture, %d ms at most", (int)(n * 1000000LL / w), (int)(sum / n / 1000), (int)(most / 1000)); n = 0; sum = most = 0; since = esp_timer_get_time(); }
    }
}
void plat_scene_run(bool on)
{
    static bool made;
    on_ = on;
    if (!go) go = xSemaphoreCreateBinary();
    if (!on) return;
    if (!made) made = xTaskCreatePinnedToCoreWithCaps(scene_task, "scene", 20480, NULL, 4, NULL, tskNO_AFFINITY, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS;
    xSemaphoreGive(go);
}
void plat_scene_free(void) { if (bare || on_) return; drop_ = true; xSemaphoreGive(go); for (int i = 0; i < 50 && drop_; i++) vTaskDelay(pdMS_TO_TICKS(10)); }
const uint16_t *plat_scene_frame(void)
{
    if (!ready) return NULL;
    __sync_synchronize();
    const uint16_t *p = pic[back]; back = !back; ready = false; xSemaphoreGive(go);
    return p;
}
void plat_tidy(void)
{
    plat_scene_free();
    ESP_LOGI(TAG, "tidied up: %d KB main memory free, %d KB in one piece, %d KB fast", (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024, (int)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) / 1024, (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024);
}
