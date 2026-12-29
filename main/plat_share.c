// The board's side of Share: its own task, and no naps for the Wi-Fi chip while files arrive.
#include "share/share.h"
#include "internal.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_wifi.h"
#include "freertos/idf_additions.h"
#include <stdio.h>
static SemaphoreHandle_t mu; static void (*go)(void);
static void task(void *u) { (void)u; go(); vTaskDelete(NULL); }
bool plat_share_task(void (*fn)(void)) { go = fn; if (!mu) mu = xSemaphoreCreateMutex(); return mu && xTaskCreatePinnedToCoreWithCaps(task, "share", 10240, NULL, 4, NULL, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS; }
void plat_share_lock(void) { if (mu) xSemaphoreTake(mu, portMAX_DELAY); }
void plat_share_unlock(void) { if (mu) xSemaphoreGive(mu); }
void plat_share_fast(bool on)
{
    static wifi_ps_type_t was = WIFI_PS_MIN_MODEM; if (on) esp_wifi_get_ps(&was);
    esp_err_t e = esp_wifi_set_ps(on ? WIFI_PS_NONE : was); ESP_LOGI("share", "Wi-Fi naps %s: %s, fast memory %d KB", on ? "off" : "on", esp_err_to_name(e), (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) / 1024);
}
void plat_share_name(char *o, int n) { uint8_t m[6] = { 0 }; esp_efuse_mac_get_default(m); snprintf(o, n, "hands OS %02X%02X", m[4], m[5]); }
