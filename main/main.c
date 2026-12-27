#include "internal.h"
#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_ota_ops.h"
#include "nvs_flash.h"
#include "ui/ui.h"

static const char *TAG = "os";
extern void plat_begin(void);

// Frame timing, written to the log while things are moving
static struct { uint32_t n, slow; int64_t t0, sum, max, last, gap; } fr;
static void on_frame(lv_event_t *e)
{
    int64_t t = esp_timer_get_time();
    if (lv_event_get_code(e) == LV_EVENT_RENDER_START) { fr.t0 = t; return; }
    int64_t d = t - fr.t0;
    if (t - fr.last < 100000) { fr.gap += t - fr.last; fr.n++; fr.sum += d; if (d > fr.max) fr.max = d; if (d > 33000) fr.slow++; }
    fr.last = t;
}
static void stats(void)
{
    if (fr.n > 20) ESP_LOGI(TAG, "motion: %d frames, %d fps, draw %d ms avg %d ms max, %d slow", (int)fr.n, (int)(fr.n * 1000000LL / (fr.gap ? fr.gap : 1)), (int)(fr.sum / fr.n / 1000), (int)(fr.max / 1000), (int)fr.slow);
    fr.n = fr.slow = 0; fr.sum = fr.max = fr.gap = 0;
}
static void art_task(void *a)
{
    int64_t t = esp_timer_get_time();
    art_load_all();
    ESP_LOGI(TAG, "artwork ready in %d ms", (int)((esp_timer_get_time() - t) / 1000));
    ui_loading_done();
    for (int i = 0; i < 5; i++) { vTaskDelay(pdMS_TO_TICKS(3000)); stats(); }
    ESP_LOGI(TAG, "free memory: %d KB fast (lowest %d), %d KB main", (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024, (int)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024, (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
    esp_ota_mark_app_valid_cancel_rollback();      // it started and stayed up: keep this version
    for (;;) { stats(); vTaskDelay(pdMS_TO_TICKS(3000)); }
}
void app_main(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) { nvs_flash_erase(); nvs_flash_init(); }
    plat_begin();

    // The panel is portrait. Rotating by 90 degrees maps panel (x, y) to screen (y, 479 - x); touch has to follow the same path.
    bsp_display_cfg_t c = {
        .lv_adapter_cfg = ESP_LV_ADAPTER_DEFAULT_CONFIG(),
        .rotation = cfg.flip ? ESP_LV_ADAPTER_ROTATE_270 : ESP_LV_ADAPTER_ROTATE_90,
        .tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_TRIPLE_PARTIAL,
        .touch_flags = { .swap_xy = 1, .mirror_x = !cfg.flip, .mirror_y = cfg.flip },
    };
    c.lv_adapter_cfg.task_stack_size = 20 * 1024;
    c.lv_adapter_cfg.task_priority = 6;
    if (!bsp_display_start_with_config(&c)) { ESP_LOGE(TAG, "display did not start"); return; }
    agents_begin();            // the screens ask it for news from the start
    bsp_display_lock(portMAX_DELAY);
    art_load_boot();
    ui_init();
    lv_display_add_event_cb(lv_display_get_default(), on_frame, LV_EVENT_RENDER_START, NULL);
    lv_display_add_event_cb(lv_display_get_default(), on_frame, LV_EVENT_RENDER_READY, NULL);
    bsp_display_unlock();
    vTaskDelay(pdMS_TO_TICKS(80));
    plat_brightness(cfg.brightness);
    xTaskCreatePinnedToCore(art_task, "art", 8192, NULL, 2, NULL, 0);
    wifi_begin();
    bt_begin();
    music_begin();
    weather_begin();
    ESP_LOGI(TAG, OS_NAME " " OS_VERSION " running");
}
