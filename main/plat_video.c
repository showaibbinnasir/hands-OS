// The board's side of the video player: its own task, and the chip's JPEG unpacker.
#include "video/video.h"
#include "internal.h"
#include "bsp/esp-bsp.h"
#include "driver/jpeg_decode.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/idf_additions.h"
#include <string.h>
static const char *TAG = "video"; static SemaphoreHandle_t mu; static void (*go)(void); static jpeg_decoder_handle_t dec; static uint8_t *extra; static jpeg_dec_rgb_element_order_t order = JPEG_DEC_RGB_ELEMENT_ORDER_BGR;
static struct { int n, bad; int64_t us, at, wait; } st;
static void task(void *u) { go(); vTaskDelete(NULL); }
bool plat_vp_task(void (*f)(void)) { go = f; if (!mu) mu = xSemaphoreCreateMutex(); return mu && xTaskCreatePinnedToCoreWithCaps(task, "video", 12288, NULL, 5, NULL, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS; }
void plat_vp_lock(void) { xSemaphoreTake(mu, portMAX_DELAY); }
void plat_vp_unlock(void) { xSemaphoreGive(mu); }
void plat_vp_sleep(int ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }
void *plat_vp_buf(size_t n) { jpeg_decode_memory_alloc_cfg_t c = { .buffer_direction = JPEG_DEC_ALLOC_OUTPUT_BUFFER }; size_t got; return jpeg_alloc_decoder_mem(n, &c, &got); }
bool plat_vp_begin(void)
{
    if (!dec) { jpeg_decode_engine_cfg_t c = { .timeout_ms = 60 }; esp_err_t e = jpeg_new_decoder_engine(&c, &dec); if (e != ESP_OK) { ESP_LOGE(TAG, "picture unpacker: %s", esp_err_to_name(e)); dec = NULL; return false; } }
    memset(&st, 0, sizeof st); st.at = esp_timer_get_time(); return true;
}
void plat_vp_end(void) { if (dec) { jpeg_del_decoder_engine(dec); dec = NULL; } if (extra) { heap_caps_free(extra); extra = NULL; } }
bool plat_vp_jpeg(const uint8_t *in, size_t n, uint16_t *out, size_t size, int w, int h, int *stride)
{
    if (!extra) extra = heap_caps_aligned_alloc(128, 400000, MALLOC_CAP_SPIRAM);
    if (extra) in = avi_tables(in, n, extra, 400000, &n);
    jpeg_decode_picture_info_t i; if (jpeg_decoder_get_info(in, n, &i) != ESP_OK || (int)i.width != w || (int)i.height != h) return false;
    int m = i.sample_method == JPEG_DOWN_SAMPLING_YUV420 || i.sample_method == JPEG_DOWN_SAMPLING_YUV422 ? 16 : 8, mh = i.sample_method == JPEG_DOWN_SAMPLING_YUV420 ? 16 : 8; *stride = (w + m - 1) / m * m; if ((size_t)*stride * ((h + mh - 1) / mh * mh) * 2 > size) return false;
    const jpeg_decode_cfg_t c = { .output_format = JPEG_DECODE_OUT_FORMAT_RGB565, .rgb_order = order, .conv_std = JPEG_YUV_RGB_CONV_STD_BT601 }; uint32_t got; int64_t t = esp_timer_get_time();
    // The unpacker and the unit that turns the picture for the screen copy through the same hardware. When both run at once, one of them can wait forever and the screen
    // stands still (espressif/esp-idf#19108). The screen task holds this lock while it draws, so with it they take turns: 3 ms here, about 15 there.
    if (bsp_display_lock(8000) != ESP_OK) { ESP_LOGE(TAG, "the screen task hasn't answered for 8 seconds, starting again"); esp_restart(); }
    st.wait += esp_timer_get_time() - t; t = esp_timer_get_time();
    bool ok = jpeg_decoder_process(dec, &c, in, n, (uint8_t *)out, size, &got) == ESP_OK; int64_t e = esp_timer_get_time(); bsp_display_unlock();
    st.us += e - t; st.n++; st.bad += !ok;
    if (e - st.at > 5000000) { ESP_LOGI(TAG, "%d.%d pictures a second, %d us each, %d us waiting for the screen, %d bad, %d KB of memory free", (int)(st.n * 1000000LL / (e - st.at)), (int)(st.n * 10000000LL / (e - st.at) % 10), (int)(st.us / (st.n ? st.n : 1)), (int)(st.wait / (st.n ? st.n : 1)), st.bad, (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024); memset(&st, 0, sizeof st); st.at = e; }
    return ok;
}
