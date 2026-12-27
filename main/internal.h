#pragma once
#include "plat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
void ev_push(uint8_t type, uint32_t num, const char *who, const char *msg);
bool nv_get(const char *key, void *p, size_t n);
void nv_set(const char *key, const void *p, size_t n);
void wifi_begin(void);
void bt_begin(void);
void music_begin(void);
void weather_begin(void);
void agents_begin(void);
extern char radio_ver[24];       // empty until known; "Factory" when the chip is too old to say
bool radio_link(void);          // brings up the wireless chip once; blocking
void clock_begin(void);
