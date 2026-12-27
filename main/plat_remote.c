// Remote on the board: infrared on GPIO 30 (receiver) and GPIO 29 (sender), saved controllers, and every finger on the glass.
#include "internal.h"
#include "remote/remote.h"
#include "bsp/esp-bsp.h"
#include "driver/gpio.h"
#include "driver/rmt_encoder.h"
#include "driver/rmt_rx.h"
#include "driver/rmt_tx.h"
#include "esp_heap_caps.h"
#include "esp_lcd_touch.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/idf_additions.h"
#include "lvgl.h"
#include <string.h>
#define G_RECV 30
#define G_SEND 29
#define SYM 192
static const char *TAG = "remote";
bool nv_get(const char *key, void *p, size_t n); void nv_set(const char *key, const void *p, size_t n);

/* ================================================================ saving. The settings store is only used from the timer task, whose stack is in the fast memory. */
static SemaphoreHandle_t mx, idle_; static esp_timer_handle_t tm; static bool dirty[RM_MAX], dirty_c[RM_MAX];
static EXT_RAM_BSS_ATTR rm_t keep[RM_MAX]; static EXT_RAM_BSS_ATTR struct { uint32_t n; ir_t c[RM_CODES]; } codes[RM_MAX]; static bool have[RM_MAX];
static void name(char *b, int s, char k) { b[0] = 'r'; b[1] = 'm'; b[2] = k; b[3] = '0' + s; b[4] = 0; }
static struct { int what, slot; } job;                  // 1: read everything of one slot
static void store(void *a)
{
    char k[8];
    if (job.what) {
        int s = job.slot; name(k, s, 'c'); if (!nv_get(k, &keep[s], sizeof keep[s])) memset(&keep[s], 0, sizeof keep[s]);
        uint32_t n = 0; name(k, s, 'n'); if (!nv_get(k, &n, sizeof n) || n > RM_CODES) n = 0;
        name(k, s, 'i'); if (n && !nv_get(k, codes[s].c, n * sizeof(ir_t))) n = 0;
        codes[s].n = n; job.what = 0; xSemaphoreGive(idle_); return;
    }
    for (int s = 0; s < RM_MAX; s++) {
        xSemaphoreTake(mx, portMAX_DELAY);
        if (dirty_c[s]) { dirty_c[s] = false; name(k, s, 'i'); if (codes[s].n) nv_set(k, codes[s].c, codes[s].n * sizeof(ir_t)); name(k, s, 'n'); nv_set(k, &codes[s].n, 4); }      // signals first: a controller never points at one that isn't there
        if (dirty[s]) { dirty[s] = false; name(k, s, 'c'); nv_set(k, &keep[s], sizeof keep[s]); }
        xSemaphoreGive(mx);
    }
}
static void begin(void)
{
    if (mx) return;
    mx = xSemaphoreCreateMutex();
    idle_ = xSemaphoreCreateBinary(); const esp_timer_create_args_t a = { .callback = store, .name = "remotes" }; esp_timer_create(&a, &tm);
}
static void fetch(int s) { begin(); if (have[s]) return; have[s] = true; job.slot = s; job.what = 1; esp_timer_stop(tm); if (esp_timer_start_once(tm, 0) == ESP_OK) xSemaphoreTake(idle_, portMAX_DELAY); else job.what = 0; }
static void later(void) { esp_timer_stop(tm); esp_timer_start_once(tm, 700000); }
bool rm_load(int s, rm_t *c) { fetch(s); *c = keep[s]; return rm_sound(c); }
void rm_save(int s, const rm_t *c) { fetch(s); xSemaphoreTake(mx, portMAX_DELAY); keep[s] = *c; dirty[s] = true; xSemaphoreGive(mx); later(); }
int rm_load_codes(int s, ir_t *c) { fetch(s); memcpy(c, codes[s].c, codes[s].n * sizeof *c); return codes[s].n; }
void rm_save_codes(int s, const ir_t *c, int n) { fetch(s); xSemaphoreTake(mx, portMAX_DELAY); memcpy(codes[s].c, c, n * sizeof *c); codes[s].n = n; dirty_c[s] = true; xSemaphoreGive(mx); later(); }
void rm_flush(void) { if (tm && esp_timer_is_active(tm)) { esp_timer_stop(tm); esp_timer_start_once(tm, 0); } }

/* ================================================================ infrared */
static rmt_channel_handle_t rx, tx; static rmt_encoder_handle_t enc; static const char *problem; static rmt_symbol_word_t *in, *out;
static QueueHandle_t got, todo; static volatile bool listening, down, opened; static volatile uint32_t sent; static TaskHandle_t rx_h, tx_h; static ir_t last; static volatile int state_;
static volatile bool quit; static SemaphoreHandle_t ended;
static bool IRAM_ATTR rx_done(rmt_channel_handle_t c, const rmt_rx_done_event_data_t *e, void *u) { BaseType_t w = 0; int n = e->num_symbols; xQueueOverwriteFromISR(got, &n, &w); return w; }
static esp_err_t arm(void) { const rmt_receive_config_t c = { .signal_range_min_ns = 2000, .signal_range_max_ns = 12000000 }; return rmt_receive(rx, in, SYM * sizeof *in, &c); }
static void rx_task(void *a)
{
    static uint16_t us[SYM * 2]; int n; bool armed = false;
    while (!quit) {
        if (!armed && arm() == ESP_OK) armed = true;
        if (xQueueReceive(got, &n, pdMS_TO_TICKS(100)) != pdTRUE) continue;
        armed = false; if (!listening || state_ == 1) continue;
        int k = 0; for (int i = 0; i < n; i++) { if (!in[i].duration0) break; us[k++] = in[i].duration0; if (!in[i].duration1) break; us[k++] = in[i].duration1; }
        if (k < 11) continue;                         // a flicker of light, or "still pressed"
        ir_t c; bool ok = ir_pack(us, k, &c); ESP_LOGI(TAG, "heard %d lengths: %s", k, ok ? ir_name(&c) : "not clear");
        if (ok) { last = c; __sync_synchronize(); state_ = 1; } else state_ = -1;
    }
    xSemaphoreGive(ended); vTaskDelete(NULL);
}
static void put(const uint16_t *us, int n, int hz)
{
    static int now; if (hz != now) { const rmt_carrier_config_t c = { .frequency_hz = hz, .duty_cycle = .33f }; if (rmt_apply_carrier(tx, &c) == ESP_OK) now = hz; }
    int k = 0; for (int i = 0; i < n; i += 2) out[k++] = (rmt_symbol_word_t){ .duration0 = us[i], .level0 = 1, .duration1 = i + 1 < n ? us[i + 1] : 0, .level1 = 0 };
    const rmt_transmit_config_t t = { .loop_count = 0 }; if (rmt_transmit(tx, enc, out, k * sizeof *out, &t) == ESP_OK) { rmt_tx_wait_all_done(tx, 400); sent++; }
}
static void tx_task(void *a)
{
    static ir_t c; static uint16_t us[IR_MAX];
    while (!quit) {
        if (xQueueReceive(todo, &c, pdMS_TO_TICKS(100)) != pdTRUE) continue;
        int n = ir_unpack(&c, us), hz = ir_hz(&c), per = ir_period(&c); if (!n) continue;
        for (int i = 0; i < ir_times(&c); i++) { TickType_t t = xTaskGetTickCount(); put(us, n, hz); if (i + 1 < ir_times(&c)) vTaskDelayUntil(&t, pdMS_TO_TICKS(per)); }
        n = ir_again(&c, us); TickType_t t = xTaskGetTickCount();
        for (int i = 0; down && !quit && !uxQueueMessagesWaiting(todo); i++) {        // held: like a real remote, after a short wait. Never for more than 15 seconds
            vTaskDelayUntil(&t, pdMS_TO_TICKS(per)); if (!down || i * per > 15000) break;
            if (c.kind == IR_NEC || i * per >= 330) put(us, n, hz);
        }
    }
    xSemaphoreGive(ended); vTaskDelete(NULL);
}
void plat_ir_close(void)
{
    if (!opened) return;
    quit = true; down = false; listening = false; for (int i = 0; i < 2; i++) xSemaphoreTake(ended, pdMS_TO_TICKS(1500));
    if (rx) { rmt_disable(rx); rmt_del_channel(rx); } if (tx) { rmt_disable(tx); rmt_del_channel(tx); } if (enc) rmt_del_encoder(enc); rx = tx = NULL; enc = NULL;
    free(in); free(out); in = out = NULL; gpio_reset_pin(G_RECV); gpio_reset_pin(G_SEND); gpio_set_pull_mode(G_SEND, GPIO_FLOATING); opened = false;
}
bool plat_ir_open(void)
{
    if (opened) return true;
    problem = NULL; if (!got) { got = xQueueCreate(1, sizeof(int)); todo = xQueueCreate(6, sizeof(ir_t)); ended = xSemaphoreCreateCounting(2, 0); }
    in = heap_caps_calloc(SYM, sizeof *in, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); out = heap_caps_calloc(IR_MAX / 2 + 2, sizeof *out, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    const rmt_rx_channel_config_t r = { .gpio_num = G_RECV, .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 1000000, .mem_block_symbols = SYM, .flags.invert_in = true };
    const rmt_tx_channel_config_t t = { .gpio_num = G_SEND, .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 1000000, .mem_block_symbols = 48, .trans_queue_depth = 2 };
    const rmt_rx_event_callbacks_t cb = { .on_recv_done = rx_done }; const rmt_copy_encoder_config_t ec = {};
    esp_err_t e = in && out ? ESP_OK : ESP_ERR_NO_MEM; 
    if (!e) e = rmt_new_rx_channel(&r, &rx);
    if (!e) e = rmt_new_tx_channel(&t, &tx);
    if (!e) e = rmt_new_copy_encoder(&ec, &enc);
    if (!e) e = rmt_rx_register_event_callbacks(rx, &cb, NULL);
    if (!e) { gpio_set_pull_mode(G_RECV, GPIO_PULLUP_ONLY); e = rmt_enable(rx); if (!e) e = rmt_enable(tx); }
    if (e) {
        ESP_LOGW(TAG, "infrared: %s", esp_err_to_name(e)); problem = "Infrared couldn't be started";
        if (rx) { rmt_disable(rx); rmt_del_channel(rx); } if (tx) { rmt_disable(tx); rmt_del_channel(tx); } if (enc) rmt_del_encoder(enc); rx = tx = NULL; enc = NULL; free(in); free(out); in = out = NULL; return false;
    }
    quit = false; state_ = 0; xQueueReset(todo); int n; while (xQueueReceive(got, &n, 0)) {} while (xSemaphoreTake(ended, 0)) {}
    opened = true;
    if (xTaskCreatePinnedToCore(rx_task, "ir in", 3584, NULL, 5, &rx_h, 0) != pdPASS) { xSemaphoreGive(ended); problem = "Not enough memory for infrared"; }
    if (xTaskCreatePinnedToCore(tx_task, "ir out", 3072, NULL, 6, &tx_h, 0) != pdPASS) { xSemaphoreGive(ended); problem = "Not enough memory for infrared"; }
    if (problem) { plat_ir_close(); return false; }
    return true;
}
const char *plat_ir_problem(void) { return problem; }
void plat_ir_listen(bool on) { state_ = 0; listening = on; }
int plat_ir_heard(ir_t *o) { int s = state_; if (s == 1) *o = last; if (s) state_ = 0; return s; }
void plat_ir_press(const ir_t *c) { if (!opened) return; down = true; xQueueSend(todo, c, 0); }
void plat_ir_release(void) { down = false; }
uint32_t plat_ir_sent(void) { return sent; }

/* ================================================================ fingers. While a controller is in use, this reads the glass instead of the display driver and passes the first finger on. */
static lv_indev_read_cb_t was; static esp_lcd_touch_handle_t tp; static finger_t fg[5]; static int nf; static int first = -1; static lv_point_t at;
static void read_all(lv_indev_t *i, lv_indev_data_t *d)
{
    static int miss; esp_lcd_touch_point_data_t p[5] = { 0 }; uint8_t n = 0;
    if (esp_lcd_touch_read_data(tp) != ESP_OK || esp_lcd_touch_get_data(tp, p, &n, 5) != ESP_OK) { if (++miss > 5) nf = 0; }        // no news for long: let go of everything
    else { miss = 0; nf = n > 5 ? 5 : n; for (int k = 0; k < nf; k++) fg[k] = (finger_t){ p[k].track_id, p[k].x > 799 ? 799 : p[k].x, p[k].y > 479 ? 479 : p[k].y }; }
    static int old[5], no; int k = -1; for (int j = 0; j < nf; j++) if (fg[j].id == first) k = j;
    bool let_go = first >= 0 && k < 0; if (k < 0) first = -1;
    if (k < 0 && !let_go) for (int j = 0; j < nf && k < 0; j++) { bool seen = false; for (int q = 0; q < no; q++) seen |= old[q] == fg[j].id; if (!seen) { k = j; first = fg[j].id; } }      // only a finger that has just landed
    no = nf; for (int j = 0; j < nf; j++) old[j] = fg[j].id;
    if (k >= 0) { at.x = fg[k].x; at.y = fg[k].y; }
    d->point = at; d->state = k >= 0 ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}
void plat_fingers(bool on)
{
    lv_indev_t *i = bsp_display_get_input_dev(); if (!i || on == (was != NULL)) return;
    lv_timer_t *t = lv_indev_get_read_timer(i);
    if (on) {
        struct { uint32_t magic; esp_lcd_touch_handle_t h; } *c = lv_indev_get_driver_data(i); tp = c && c->magic == 0x54435458 ? c->h : NULL; if (!tp) return;      // how the display driver keeps its touch handle, same as in plat_games.c
        was = lv_indev_get_read_cb(i); nf = 0; first = -1; lv_indev_set_read_cb(i, read_all); if (t) lv_timer_set_period(t, 10);
    } else { lv_indev_set_read_cb(i, was); was = NULL; nf = 0; if (t) lv_timer_set_period(t, LV_DEF_REFR_PERIOD); lv_indev_wait_release(i); }
}
int plat_fingers_get(finger_t *o, int max) { int n = nf < max ? nf : max; memcpy(o, fg, n * sizeof *o); return n; }
