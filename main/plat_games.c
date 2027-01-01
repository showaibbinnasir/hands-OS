// Runs a game on the board: it gets the whole screen, five fingers and the speaker until the player leaves it.
#include "games/names.h"
#include "games/platform.h"
#include "games/gfx.h"
#include "games.h"
#include "apps/apps.h"
#include "files/files.h"
#include "media/media.h"
#include "internal.h"
#include "weather/wx.h"
#include "bsp/esp-bsp.h"
#include "driver/ppa.h"
#include "esp_heap_caps.h"
#include "esp_lcd_touch.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/idf_additions.h"
#include "freertos/semphr.h"
#include "nvs.h"

void ui_game_on(void);
static const char *TAG = "games";
#define PW 480
#define PH 800
uint16_t *g_scr;
static uint16_t *buf[2]; static bool sharp;
static lv_display_t *disp; static esp_lcd_touch_handle_t tp; static ppa_client_handle_t ppa;
static SemaphoreHandle_t go, turn_req, turn_done, half_go, half_done, nv_done;
static const uint16_t *turn_src; static bool turn_sharp;
static volatile bool running; static volatile int which; static const char *problem;
static struct { char path[80], name[32]; int vol; uint8_t *b; size_t n; } app; static bool is_app;
static const char *g_name(void) { return is_app ? app.name : GAME[which].name; }
static struct { int n; int64_t t0, turn, work, last; uint32_t wall, busy, slow, paint, calls, disk, w1, c1, d1; } st; static uint32_t nv_us;       // slow: the slowest picture, and what it was busy with. w1, c1, d1: the counters when this picture began

/* ---- picture: 800x480 or 400x240, turned to fit the upright panel ---- */
static void turn_cpu(const uint16_t *s, uint16_t *fb, bool full)
{
    int w = full ? 800 : 400, h = full ? 480 : 240, T = 16;
    for (int y0 = 0; y0 < h; y0 += T) for (int x0 = 0; x0 < w; x0 += T) for (int x = x0; x < x0 + T; x++) {
        const uint16_t *p = s + (y0 + T - 1) * w + x; int step = -w;                      // panel column = 479 - y, panel row = x
        int col = h - (y0 + T), row = x;
        if (cfg.flip) { p = s + y0 * w + x; step = w; col = y0; row = w - 1 - x; }
        if (full) { uint16_t *d = fb + row * PW + col; for (int k = 0; k < T; k++, p += step) d[k] = *p; }
        else {
            uint32_t *a = (uint32_t *)(fb + row * 2 * PW + col * 2), *b = a + PW / 2;
            for (int k = 0; k < T; k++, p += step) { uint32_t c = *p | (uint32_t)*p << 16; a[k] = c; b[k] = c; }
        }
    }
}
static bool turn_ppa(const uint16_t *s, uint16_t *fb)
{
    if (!ppa) return false;
    ppa_srm_oper_config_t op = {
        .in = { .buffer = s, .pic_w = 800, .pic_h = 480, .block_w = 800, .block_h = 480, .srm_cm = PPA_SRM_COLOR_MODE_RGB565 },
        .out = { .buffer = fb, .buffer_size = PW * PH * 2, .pic_w = PW, .pic_h = PH, .srm_cm = PPA_SRM_COLOR_MODE_RGB565 },
        .rotation_angle = cfg.flip ? PPA_SRM_ROTATION_ANGLE_90 : PPA_SRM_ROTATION_ANGLE_270, .scale_x = 1, .scale_y = 1, .mode = PPA_TRANS_MODE_BLOCKING };
    return ppa_do_scale_rotate_mirror(ppa, &op) == ESP_OK;
}
static void turn_task(void *a)
{
    for (;;) {
        xSemaphoreTake(turn_req, portMAX_DELAY);
        int64_t t = esp_timer_get_time();
        uint16_t *fb = esp_lv_adapter_dummy_draw_get_free_buf(disp);
        if (fb) {
            if (!turn_sharp || !turn_ppa(turn_src, fb)) turn_cpu(turn_src, fb, turn_sharp);
            st.turn += esp_timer_get_time() - t;
            esp_lv_adapter_dummy_draw_flush_buf(disp, fb);       // shown at the next refresh
        } else vTaskDelay(pdMS_TO_TICKS(15));
        xSemaphoreGive(turn_done);
    }
}
void plat_set_hires(bool on)
{
    if (on == sharp && g_scr) return;
    xSemaphoreTake(turn_done, portMAX_DELAY);
    sharp = on; gfx_set_scale(on ? 2 : 1); g_scr = buf[0];
    xSemaphoreGive(turn_done);
}
void plat_present(void)
{
    int64_t now = esp_timer_get_time(); st.work += now - st.last; if (now - st.last > st.slow) { st.slow = now - st.last; st.paint = dr_wall - st.w1; st.calls = dr_calls - st.c1; st.disk = nv_us - st.d1; }
    if (++st.n == 600) {
        ESP_LOGI(TAG, "%s: %d fps, %d ms to draw, %d ms to turn, fast memory %d KB, main %d KB", g_name(), (int)(600 * 1000000LL / (now - st.t0)), (int)(st.work / 600000), (int)(st.turn / 600000),
            (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024, (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
        if (is_app) ESP_LOGI(TAG, "%s: of that %d ms painting (%d ms of work, shared by two cores) and %d ms the app itself. Slowest picture %d ms: %d painting %d things, %d saving", g_name(), (int)((dr_wall - st.wall) / 600000), (int)((dr_busy - st.busy) / 600000),
            (int)((st.work - (dr_wall - st.wall)) / 600000), (int)(st.slow / 1000), (int)(st.paint / 1000), (int)st.calls, (int)(st.disk / 1000));
        st.n = 0; st.t0 = now; st.turn = st.work = 0; st.slow = 0; st.wall = dr_wall; st.busy = dr_busy;
    }
    xSemaphoreTake(turn_done, portMAX_DELAY);
    turn_src = g_scr; turn_sharp = sharp; g_scr = g_scr == buf[0] ? buf[1] : buf[0];
    xSemaphoreGive(turn_req);
    st.w1 = dr_wall; st.c1 = dr_calls; st.d1 = nv_us; st.last = esp_timer_get_time();
}
uint32_t plat_ms(void) { return esp_timer_get_time() / 1000; }
uint32_t plat_us(void) { return esp_timer_get_time(); }

/* ---- a second pair of hands for heavy pictures ---- */
static void (*volatile half_fn)(int);
static void half_task(void *a) { for (;;) { xSemaphoreTake(half_go, portMAX_DELAY); half_fn(1); xSemaphoreGive(half_done); } }
void plat_dual(void (*fn)(int)) { half_fn = fn; xSemaphoreGive(half_go); fn(0); xSemaphoreTake(half_done, portMAX_DELAY); }

/* ---- fingers ---- */
void plat_get_touch(touch_state_t *t)
{
    static touch_state_t last; static int miss;
    t->n = 0;
    if (!tp) return;
    esp_lcd_touch_point_data_t p[MAX_TOUCH] = { 0 }; uint8_t n = 0;
    if (esp_lcd_touch_read_data(tp) != ESP_OK || esp_lcd_touch_get_data(tp, p, &n, MAX_TOUCH) != ESP_OK) { if (++miss < 4) *t = last; return; }
    miss = 0;
    for (int i = 0; i < n && i < MAX_TOUCH; i++) { t->x[i] = p[i].x > 799 ? 399 : p[i].x / 2; t->y[i] = p[i].y > 479 ? 239 : p[i].y / 2; t->n++; }
    last = *t;
}
/* ---- volume and saved games. The settings store may only be used from a task whose stack is in the fast memory. ---- */
void snd_set_volume(int v) { cfg.volume = v < 0 ? 0 : v > 100 ? 100 : v; plat_cfg_save(); }
int snd_get_volume(void) { return cfg.volume; }
static struct { const char *key; void *p; size_t n, got; bool save, ok; } nv; static esp_timer_handle_t nv_t;
static void nv_run(void *a)
{
    nvs_handle_t h; size_t l = nv.n; nv.ok = false; nv.got = 0;
    if (nvs_open("arcade", nv.save ? NVS_READWRITE : NVS_READONLY, &h) == ESP_OK) {
        esp_err_t e = nv.save ? nvs_set_blob(h, nv.key, nv.p, nv.n) : nvs_get_blob(h, nv.key, nv.p, &l);
        if (e == ESP_OK && nv.save) e = nvs_commit(h);
        nv.got = e == ESP_OK ? l : 0;
        nvs_close(h); nv.ok = e == ESP_OK && l == nv.n;
        if (e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND) ESP_LOGW(TAG, "%s %s (%d bytes): %s", nv.save ? "saving" : "loading", nv.key, (int)nv.n, esp_err_to_name(e));
    }
    xSemaphoreGive(nv_done);
}
static bool nv_do(const char *k, void *p, size_t n, bool save) { uint32_t t = plat_us(); nv.key = k; nv.p = p; nv.n = n; nv.save = save; if (esp_timer_start_once(nv_t, 0) != ESP_OK) return false; xSemaphoreTake(nv_done, portMAX_DELAY); nv_us += plat_us() - t; return nv.ok; }
bool plat_load(const char *k, void *p, size_t n) { return nv_do(k, p, n, false); }
void plat_save(const char *k, const void *p, size_t n) { nv_do(k, (void *)p, n, true); }
int plat_load_any(const char *k, void *p, size_t max) { nv_do(k, p, max, false); return nv.got; }
volatile int g_selftest_req;
bool plat_doom_available(void) { return false; }
void plat_launch_doom(void) { }
void *game_fast(size_t n, unsigned caps)
{
    if ((caps & MALLOC_CAP_INTERNAL) && heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) < n + 56 * 1024) return NULL;
    return (heap_caps_malloc)(n, caps);
}

/* ---- start and finish ---- */
static void patience(bool on)          // some games think or paint for seconds on their core: that is not a fault
{
    const esp_task_wdt_config_t c = { .timeout_ms = 5000, .idle_core_mask = on ? 1 : 3, .trigger_panic = false };
    esp_task_wdt_reconfigure(&c);
}
static bool app_read(void)               // the whole package goes into memory, so the card may be taken out while the app runs
{
    if (!plat_vol_hold(app.vol)) { problem = "The memory card was taken out."; return false; }
    FILE *f = fopen(app.path, "rb"); long n = 0; if (f) { fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET); }
    app.b = n > 0 && n <= APP_BIG ? BIG_ALLOC(n) : NULL; app.n = 0;
    while (app.b && app.n < (size_t)n) { size_t w = n - app.n, k = fread(app.b + app.n, 1, w > 16384 ? 16384 : w, f); if (!k) break; app.n += k; }
    if (f) fclose(f);
    plat_vol_let(app.vol);
    if (app.b && app.n == (size_t)n) return true;
    problem = "The app couldn't be read. Remove it and install it again."; return false;
}
static void play(void)
{
    if (is_app && !app_read()) return;
    const bool hi = is_app || GAME[which].sharp;
    for (int i = 0; i < 2; i++) if (!buf[i]) buf[i] = heap_caps_aligned_calloc(128, 1, 800 * 480 * 2, MALLOC_CAP_SPIRAM);
    if (!buf[0] || !buf[1]) { problem = "Not enough memory. Restart the board and try again."; return; }
    disp = lv_display_get_default();
    struct { uint32_t magic; esp_lcd_touch_handle_t h; } *t = lv_indev_get_driver_data(bsp_display_get_input_dev());      // how the display driver keeps its touch handle
    tp = t && t->magic == 0x54435458 ? t->h : NULL;
    if (!tp) { problem = "The touch screen couldn't be handed over."; return; }
    if (esp_lv_adapter_set_dummy_draw(disp, true) != ESP_OK) { problem = "The screen couldn't be handed over."; return; }
    bsp_display_lock(portMAX_DELAY); ui_game_on(); bsp_display_unlock();
    esp_lv_adapter_pause(2000);
    plat_scene_free();
    sharp = !hi; g_scr = NULL; plat_set_hires(hi);
    game_snd_run(true);
    touch_state_t f; for (int i = 0; i < 100; i++) { plat_get_touch(&f); if (!f.n) break; vTaskDelay(pdMS_TO_TICKS(10)); }     // wait for the finger that opened it
    ESP_LOGI(TAG, "%s starts, %d KB main memory free", g_name(), (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
    st.n = 0; st.turn = st.work = 0; st.slow = 0; st.wall = st.w1 = dr_wall; st.busy = dr_busy; st.c1 = dr_calls; st.d1 = nv_us; st.t0 = st.last = esp_timer_get_time();
    patience(true);
    if (is_app) app_play(app.b, app.n); else GAME[which].run();
    patience(false);
    game_snd_run(false);
    xSemaphoreTake(turn_done, portMAX_DELAY); xSemaphoreGive(turn_done);
    esp_lv_adapter_resume();
    esp_lv_adapter_set_dummy_draw(disp, false);
}
static void game_task(void *a)
{
    for (;;) {
        xSemaphoreTake(go, portMAX_DELAY);
        play();
        game_take_back();
        if (app.b) { BIG_FREE(app.b); app.b = NULL; }
        for (int i = 0; i < 2; i++) { heap_caps_free(buf[i]); buf[i] = NULL; }
        ESP_LOGI(TAG, "%s ended: %s, fast memory %d KB, main %d KB", g_name(), problem ? problem : "fine", (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024, (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
        running = false;
    }
}
#define BIG_TASK(f, name, stack, prio, core) (xTaskCreatePinnedToCoreWithCaps(f, name, stack, NULL, prio, NULL, core, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS)
static bool start(int i, bool a)
{
    static bool made;
    if (running) return false;
    if (!made) {
        SemaphoreHandle_t *s[] = { &go, &turn_req, &turn_done, &half_go, &half_done, &nv_done };
        for (int k = 0; k < 6; k++) *s[k] = xSemaphoreCreateBinary();
        xSemaphoreGive(turn_done);
        const esp_timer_create_args_t a = { .callback = nv_run, .name = "saves" }; esp_timer_create(&a, &nv_t);
        ppa_client_config_t c = { .oper_type = PPA_OPERATION_SRM, .max_pending_trans_num = 1 };
        if (ppa_register_client(&c, &ppa) != ESP_OK) ppa = NULL;
        made = BIG_TASK(turn_task, "turn", 8192, 7, 0) && BIG_TASK(half_task, "half", 8192, 5, 0) && BIG_TASK(game_task, "game", 49152, 5, 1);
        if (!made) { problem = "Not enough memory. Restart the board and try again."; return false; }
    }
    problem = NULL; which = i; is_app = a; running = true;
    xSemaphoreGive(go);
    return true;
}
bool plat_game_start(int i) { return start(i, false); }
bool plat_app_start(const char *path, int vol, const char *name) { if (running) return false; snprintf(app.path, sizeof app.path, "%s", path); snprintf(app.name, sizeof app.name, "%s", name); app.vol = vol; return start(0, true); }
bool plat_game_running(void) { return running; }
const char *plat_game_problem(void) { return problem; }

/* ---- slow jobs for the screens, one after the other ---- */
typedef struct { void (*fn)(void *); void *arg; } job_t; static QueueHandle_t jobs;
static void job_task(void *a) { job_t j; for (;;) if (xQueueReceive(jobs, &j, portMAX_DELAY)) j.fn(j.arg); }
void plat_work(void (*fn)(void *), void *arg)
{
    if (!jobs) { jobs = xQueueCreate(24, sizeof(job_t)); if (!BIG_TASK(job_task, "jobs", 24576, 2, 0)) return; }
    job_t j = { fn, arg }; xQueueSend(jobs, &j, 0);
}
