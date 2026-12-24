// Included before every C file: puts LVGL's hot drawing code in internal memory.
#pragma once
#define LV_ATTRIBUTE_FAST_MEM __attribute__((section(".iram1.lvgl")))
