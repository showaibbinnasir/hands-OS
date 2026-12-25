// RoboStart on the board: noticing wires, running parts, and drawing the 3D view on both cores.
#include "internal.h"
#include "robo/robo.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "hal/gpio_ll.h"
#include "esp_cpu.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/idf_additions.h"
#include <math.h>
#include <string.h>
void plat_scene_free(void);
static const char *TAG = "robo";

/* ------------------------------------------------------------------- wires
   A bare pin fills and empties through the chip's weak resistor in well under a microsecond. A wire makes that slower, and a part that leads
   to ground or power makes it far slower or stops it. Nothing is ever driven while measuring, so a wire in the wrong hole does no harm. */
static const uint8_t WATCH[] = { 2, 3, 4, 5, 21, 22, 28, 29, 30, 31, 32, 49, 50, 51, 52 };
#define NW ((int)sizeof WATCH)
#define LIMIT 3000                            // 7.5 microseconds
typedef struct { uint16_t up[NW], down[NW]; } base_t;
static base_t base; static volatile bool watching; static volatile uint64_t used; static volatile uint32_t rev; static TaskHandle_t pins_h;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static void idle_pin(int g) { gpio_set_direction(g, GPIO_MODE_INPUT); gpio_set_pull_mode(g, GPIO_FLOATING); }
// Lets the pin fill for d clock ticks, then looks once. Reading a pin is slow, looking once after an exact wait is not, so this is good to a few ticks.
static bool IRAM_ATTR reached(int g, bool up, int d)
{
    if (up) { gpio_ll_pullup_dis(&GPIO, g); gpio_ll_pulldown_en(&GPIO, g); } else { gpio_ll_pulldown_dis(&GPIO, g); gpio_ll_pullup_en(&GPIO, g); }
    esp_rom_delay_us(8);
    portENTER_CRITICAL(&mux);
    if (up) { gpio_ll_pulldown_dis(&GPIO, g); gpio_ll_pullup_en(&GPIO, g); } else { gpio_ll_pullup_dis(&GPIO, g); gpio_ll_pulldown_en(&GPIO, g); }
    (void)gpio_ll_get_level(&GPIO, g);                             // makes sure the switch has happened, and hides the small differences between bare pins
    uint32_t t = esp_cpu_get_cycle_count(); while (esp_cpu_get_cycle_count() - t < (uint32_t)d) { }
    bool l = gpio_ll_get_level(&GPIO, g);
    portEXIT_CRITICAL(&mux);
    return l == up;
}
static int measure(int g, bool up)            // halves the gap until the moment is found
{
    if (!reached(g, up, LIMIT)) return LIMIT;
    int lo = 0, hi = LIMIT;
    while (hi - lo > 6) { int m = (lo + hi) / 2, n = reached(g, up, m) + reached(g, up, m) + reached(g, up, m); if (n >= 2) hi = m; else lo = m; }
    return hi;
}
static bool more(int now, int was, bool on) { return now > was + was / 4 + (on ? 35 : 60); }      // harder to become "in use" than to stay it
static int middle(const int *v) { int a[NW]; for (int i = 0; i < NW; i++) { int q = v[i], k = i; for (; k && a[k - 1] > q; k--) a[k] = a[k - 1]; a[k] = q; } return a[NW / 2]; }
static void learn(uint16_t *bare, const int *now, bool *changed)         // the quickest ever seen is the bare pin; one that is slow from the start may already hold a wire, so it is never taken as much slower than the rest
{
    int m = middle(now);
    for (int i = 0; i < NW; i++) { int v = now[i] < m + 80 ? now[i] : m + 80; if (v < bare[i]) { *changed |= bare[i] - v > 12; bare[i] = v; } }
}
static void pins_task(void *a)
{
    uint8_t seen[NW] = { 0 }; int n = 0; bool fresh = true;
    if (!nv_get("robo_b3", &base, sizeof base)) memset(&base, 0xFF, sizeof base);
    for (;;) {
        if (!watching) { if (!fresh) for (int i = 0; i < NW; i++) idle_pin(WATCH[i]); fresh = true; memset(seen, 0, sizeof seen); used = 0; ulTaskNotifyTake(pdTRUE, portMAX_DELAY); continue; }
        if (fresh) { for (int i = 0; i < NW; i++) { gpio_reset_pin(WATCH[i]); idle_pin(WATCH[i]); } fresh = false; }
        int up[NW], dn[NW]; uint64_t u = used; bool lower = false;
        for (int i = 0; i < NW; i++) { up[i] = measure(WATCH[i], true); dn[i] = measure(WATCH[i], false); gpio_ll_pulldown_dis(&GPIO, WATCH[i]); gpio_ll_pullup_dis(&GPIO, WATCH[i]); }
        learn(base.up, up, &lower); learn(base.down, dn, &lower);
        for (int i = 0; i < NW; i++) {
            bool is = u >> WATCH[i] & 1, on = more(up[i], base.up[i], is) || more(dn[i], base.down[i], is);
            if (on == is) seen[i] = 0; else if (++seen[i] >= 4) { seen[i] = 0; u ^= 1ull << WATCH[i]; ESP_LOGI(TAG, "GPIO %d %s: %d/%d, bare %d/%d", WATCH[i], on ? "in use" : "free", up[i], dn[i], base.up[i], base.down[i]); }
        }
        used = u; rev++;
        if (lower) nv_set("robo_b3", &base, sizeof base);
        if (n++ % 500 == 0) { char b[260]; int k = 0; for (int i = 0; i < NW; i++) k += snprintf(b + k, sizeof b - k, " %d:%d/%d", WATCH[i], up[i], dn[i]); ESP_LOGI(TAG, "pins%s", b); }
        vTaskDelay(pdMS_TO_TICKS(110));
    }
}
void plat_pins_watch(bool on)
{
    if (on == watching) return;
    if (on) { rev = 0; used = 0; }
    watching = on;
    if (!pins_h) { if (on) xTaskCreatePinnedToCore(pins_task, "pins", 4096, NULL, 3, &pins_h, 0); }
    else xTaskNotifyGive(pins_h);
}
uint64_t plat_pins_used(uint32_t *r) { *r = rev; return used; }

/* ------------------------------------------------------------------- parts */
static volatile int part; static robo_t st; static volatile int64_t t_up; static volatile int echo_us; static TaskHandle_t part_h;
#define CH LEDC_CHANNEL_5
static bool pwm(int gpio, int hz, int bits)
{
    ledc_timer_config_t t = { .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_3, .duty_resolution = bits, .freq_hz = hz, .clk_cfg = LEDC_AUTO_CLK };
    esp_err_t e = ledc_timer_config(&t); if (e) { ESP_LOGE(TAG, "timer: %s", esp_err_to_name(e)); return false; }
    ledc_channel_config_t c = { .speed_mode = LEDC_LOW_SPEED_MODE, .channel = CH, .timer_sel = LEDC_TIMER_3, .gpio_num = gpio, .duty = 0 };
    e = ledc_channel_config(&c); if (e) ESP_LOGE(TAG, "channel: %s", esp_err_to_name(e));
    return e == ESP_OK;
}
static void IRAM_ATTR echo_isr(void *a) { int64_t t = esp_timer_get_time(); if (gpio_get_level(G_ECHO)) t_up = t; else if (t_up) { echo_us = t - t_up; t_up = 0; } }
static void part_task(void *a)
{
    int miss = 0, same = 0; bool raw = false;
    for (;;) {
        int p = part;
        if (p == PT_SONAR) {
            echo_us = 0; t_up = 0;
            gpio_set_level(G_TRIG, 1); esp_rom_delay_us(12); gpio_set_level(G_TRIG, 0);
            vTaskDelay(pdMS_TO_TICKS(45));
            int us = echo_us;
            if (us > 100 && us < 26000) { float cm = us / 58.3f; st.cm = st.heard ? st.cm * .5f + cm * .5f : cm; if (fabsf(cm - st.cm) > 12) st.cm = cm; st.heard = true; miss = 0; } else if (++miss > 12) st.heard = false;
            vTaskDelay(pdMS_TO_TICKS(15));
        } else if (p == PT_BUTTON) {
            bool d = !gpio_get_level(G_BUTTON); if (d == raw) { if (same < 9) same++; } else { raw = d; same = 0; }
            if (same == 3 && raw != st.pressed) { st.pressed = raw; if (raw) st.presses++; }
            vTaskDelay(pdMS_TO_TICKS(5));
        } else { miss = 0; same = 0; raw = false; ulTaskNotifyTake(pdTRUE, portMAX_DELAY); }
    }
}
bool plat_part_start(int p)
{
    plat_part_stop(); plat_pins_watch(false); vTaskDelay(pdMS_TO_TICKS(120));        // the wire watcher lets go first
    st = (robo_t){ .ok = true };
    if (p == PT_LED) st.ok = pwm(G_LED, 5000, 10);
    if (p == PT_SERVO) st.ok = pwm(G_SERVO, 50, 14);
    if (p == PT_SONAR) {
        gpio_set_level(G_TRIG, 0); gpio_set_direction(G_TRIG, GPIO_MODE_OUTPUT);
        gpio_set_direction(G_ECHO, GPIO_MODE_INPUT); gpio_set_pull_mode(G_ECHO, GPIO_PULLDOWN_ONLY); gpio_set_intr_type(G_ECHO, GPIO_INTR_ANYEDGE);
        esp_err_t e = gpio_install_isr_service(0); if (e && e != ESP_ERR_INVALID_STATE) st.ok = false;
        if (st.ok) { gpio_isr_handler_add(G_ECHO, echo_isr, NULL); gpio_intr_enable(G_ECHO); }
    }
    if (p == PT_BUTTON) { gpio_set_direction(G_BUTTON, GPIO_MODE_INPUT); gpio_set_pull_mode(G_BUTTON, GPIO_PULLUP_ONLY); }
    if (!st.ok) st.problem = "This part couldn't be started. Restart the board and try again.";
    part = p;
    if (!part_h) xTaskCreatePinnedToCore(part_task, "part", 3072, NULL, 5, &part_h, 0); else xTaskNotifyGive(part_h);
    ESP_LOGI(TAG, "part %d started: %s", p, st.ok ? "ok" : "failed");
    return st.ok;
}
void plat_part_stop(void)
{
    int p = part; if (!p) return;
    part = PT_NONE;
    if (p == PT_LED || p == PT_SERVO) { ledc_stop(LEDC_LOW_SPEED_MODE, CH, 0); idle_pin(p == PT_LED ? G_LED : G_SERVO); gpio_reset_pin(p == PT_LED ? G_LED : G_SERVO); idle_pin(p == PT_LED ? G_LED : G_SERVO); }
    if (p == PT_SONAR) { gpio_intr_disable(G_ECHO); gpio_isr_handler_remove(G_ECHO); vTaskDelay(pdMS_TO_TICKS(70)); idle_pin(G_TRIG); idle_pin(G_ECHO); }
    if (p == PT_BUTTON) idle_pin(G_BUTTON);
}
void plat_part_set(float v)
{
    uint32_t d;
    if (part == PT_LED) { v = v < 0 ? 0 : v > 1 ? 1 : v; d = v <= 0 ? 0 : 1 + v * v * 1023; }        // the eye sees dim light better, so the steps are not even
    else if (part == PT_SERVO) { v = v < 0 ? 0 : v > 180 ? 180 : v; d = (500 + v * 1900 / 180) * 16384 / 20000; }
    else return;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, CH, d); ledc_update_duty(LEDC_LOW_SPEED_MODE, CH);
}
void plat_part_get(robo_t *o) { *o = st; }

/* ---------------------------------------------------------------------- 3D */
#define MAXPX (744 * 372)
static uint16_t *pic[2]; static int back; static volatile bool want, have, failed, busy, done; static r3_t job, made; static SemaphoreHandle_t go, h_go, h_done; static void (*volatile h_fn)(int);
static void half_task(void *a) { for (;;) { xSemaphoreTake(h_go, portMAX_DELAY); h_fn(1); xSemaphoreGive(h_done); } }
static void both(void (*fn)(int)) { h_fn = fn; xSemaphoreGive(h_go); fn(0); xSemaphoreTake(h_done, portMAX_DELAY); }
static void r3_task(void *a)
{
    int n = 0; int64_t sum = 0, since = 0;
    for (;;) {
        xSemaphoreTake(go, portMAX_DELAY);
        if (want && !have && !failed) {
            int64_t t = esp_timer_get_time(); bool ok = false; plat_scene_free();
            for (int k = 0; k < 6 && !ok && want; k++) {                    // something else may just be letting go of its memory
                if (k) vTaskDelay(pdMS_TO_TICKS(400));
                ok = r3_load(); for (int i = 0; i < 2 && ok; i++) if (!pic[i]) ok = (pic[i] = heap_caps_aligned_calloc(64, 1, MAXPX * 2, MALLOC_CAP_SPIRAM)) != NULL;
                if (!ok) { r3_free(); for (int i = 0; i < 2; i++) { heap_caps_free(pic[i]); pic[i] = NULL; } ESP_LOGW(TAG, "not enough memory: %d KB, %d in one piece", (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024, (int)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) / 1024); }
            }
            if (!want) { if (ok) { r3_free(); for (int i = 0; i < 2; i++) { heap_caps_free(pic[i]); pic[i] = NULL; } } continue; }
            ESP_LOGI(TAG, "3D board: %s in %d ms, %d KB main memory left", ok ? "ready" : "failed", (int)((esp_timer_get_time() - t) / 1000), (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
            failed = !ok; __sync_synchronize(); have = ok;
        }
        if (!want) { if (have || failed) { have = failed = false; r3_free(); for (int i = 0; i < 2; i++) { heap_caps_free(pic[i]); pic[i] = NULL; } } busy = done = false; continue; }
        if (busy && !done && have) {
            int64_t t = esp_timer_get_time(); r3_draw(&job, pic[back], both); made = job;
            int64_t d = esp_timer_get_time() - t; if (job.fine) ESP_LOGI(TAG, "3D: fine picture in %d ms", (int)(d / 1000)); else { sum += d; if (!n++) since = t; if (n == 30) { ESP_LOGI(TAG, "3D: %d ms a picture, %d a second", (int)(sum / n / 1000), (int)(n * 1000000LL / (esp_timer_get_time() - since))); n = 0; sum = 0; } }
            __sync_synchronize(); done = true;
        }
    }
}
void plat_r3_open(bool on)
{
    static bool up;
    if (!up) {
        if (!on) return;
        go = xSemaphoreCreateBinary(); h_go = xSemaphoreCreateBinary(); h_done = xSemaphoreCreateBinary();
        up = xTaskCreatePinnedToCoreWithCaps(half_task, "r3b", 8192, NULL, 4, NULL, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS && xTaskCreatePinnedToCoreWithCaps(r3_task, "r3a", 16384, NULL, 4, NULL, 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS;
        if (!up) { failed = true; return; }
    }
    want = on; xSemaphoreGive(go);
}
bool plat_r3_ready(void) { return have && want; }
bool plat_r3_failed(void) { return failed; }
bool plat_r3_ask(const r3_t *s) { if (!have || busy) return false; job = *s; done = false; __sync_synchronize(); busy = true; xSemaphoreGive(go); return true; }
const uint16_t *plat_r3_take(r3_t *m) { if (!busy || !done || !have) return NULL; __sync_synchronize(); *m = made; const uint16_t *p = pic[back]; back = !back; busy = done = false; return p; }
