// Agents on the board: the USB cable that is also used for flashing and for the log.
#include "internal.h"
#include "agents/agents.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/idf_additions.h"
static SemaphoreHandle_t mx;
void ag_lock(void) { xSemaphoreTakeRecursive(mx, portMAX_DELAY); }
void ag_unlock(void) { xSemaphoreGiveRecursive(mx); }
uint32_t ag_ms(void) { return esp_timer_get_time() / 1000; }
void ag_send(const char *l, int n) { uart_write_bytes(UART_NUM_0, l, n); }
static void rx_task(void *a)
{
    static char b[256]; int64_t last = 0;
    for (;;) {
        int n = uart_read_bytes(UART_NUM_0, b, 1, pdMS_TO_TICKS(100));
        if (n > 0) { size_t more = 0; uart_get_buffered_data_len(UART_NUM_0, &more); if (more) { int k = uart_read_bytes(UART_NUM_0, b + 1, more < sizeof b - 1 ? more : sizeof b - 1, 0); if (k > 0) n += k; } ag_feed(b, n); }
        int64_t t = esp_timer_get_time(); if (t - last > 90000) { last = t; ag_step(); }
    }
}
void agents_begin(void)
{
    mx = xSemaphoreCreateRecursiveMutex(); ag_init(esp_random() | 1);
    esp_err_t e = uart_driver_install(UART_NUM_0, 4096, 0, 0, NULL, 0);
    if (e == ESP_OK) xTaskCreatePinnedToCore(rx_task, "agents", 4096, NULL, 4, NULL, 0);
    ESP_LOGI("agents", "cable: %s", esp_err_to_name(e));
}
