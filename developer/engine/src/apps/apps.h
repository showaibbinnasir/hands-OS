// Apps from the App Store: what is inside a package, and running one. Shared by the board and the simulator.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef ESP_PLATFORM
#include "esp_attr.h"
#define IN_BIG EXT_RAM_BSS_ATTR                    // kept in the big memory, the fast one is for Wi-Fi and the screen
#else
#define IN_BIG
#endif
#define APP_API 1                                  // what this version of hands OS offers to apps
#define APP_BIG (3 * 1024 * 1024)                  // the largest package
#define APP_ID 14
typedef struct { char id[APP_ID], name[28], line[64], ver[10], maker[32]; uint8_t api; bool game; uint32_t c1, c2; } app_info_t;

/* A package (.hap): "HAP1", number of files, then name[24] / offset / length of each, then the files. The first one is "info". */
bool hap_info(const uint8_t *b, size_t n, size_t whole, app_info_t *o);            // b may be just the beginning of a package of `whole` bytes
bool hap_find(const uint8_t *b, size_t n, const char *name, uint32_t *off, uint32_t *len);
bool app_id_ok(const char *id);
void sha256(const uint8_t *p, size_t n, uint8_t out[32]);
bool ver_newer(const char *a, const char *b);      // is a newer than b?

/* engine.c: runs the package in memory on the whole screen until it is left */
void app_play(const uint8_t *pkg, size_t n);
void app_begin(const uint8_t *pkg, size_t n);      // the same in steps, for handsDeveloper
bool app_step(void);
const char *app_problem(void);                     // why it had to close, or NULL
size_t app_memory(void);
extern uint32_t app_ticks;

/* implemented by plat_games.c on the board, and by the simulator */
bool plat_app_start(const char *path, int vol, const char *name);                  // then the same as for a game: plat_game_running, plat_game_problem
int  plat_load_any(const char *key, void *d, size_t max);                          // the number of bytes kept under this name, 0 if none
uint32_t plat_dice(void);
void plat_app_log(const char *s);
bool plat_night(void);

#ifdef APP_COST                                    // handsDeveloper adds up how much there is to draw, to tell how fast it will be on the board
extern double cost_fill, cost_mix, cost_scan;
#define COST(k, n) (cost_##k += (n))
#else
#define COST(k, n) ((void)0)
#endif
/* sound.c: unpacks an MP3 or WAV. Give the result to free() */
int16_t *app_sound_open(const uint8_t *f, size_t len, size_t max, int *n, int *hz);
/* draw.c: the drawing board for apps, 800x480 */
typedef struct { int w, h; uint32_t *px; } pict_t;
void dr_cls(uint32_t c);
void dr_rect(float x, float y, float w, float h, float r, uint32_t c, int a);
void dr_grad(int x, int y, int w, int h, uint32_t c1, uint32_t c2);
void dr_circle(float x, float y, float r, uint32_t c, int a);
void dr_ring(float x, float y, float r, float t, uint32_t c, int a);
void dr_line(float x0, float y0, float x1, float y1, float t, uint32_t c, int a);
void dr_tri(const float *p, uint32_t c, int a);
void dr_text(const char *s, float x, float y, int size, uint32_t c, int align, int a);           // align: 0 left, 1 centre, 2 right
int  dr_width(const char *s, int size);
void dr_pict(const pict_t *p, int sx, int sw, int x, int y, int tint, int a);        // tint: -1 for its own colors
void dr_keep(uint16_t *layer, bool back);          // copies the picture into the layer, or back
void dr_back(bool pressed);
void dr_flush(void);                               // all of these only note what to draw. This paints it, with both cores. Call it before the picture is shown, and before memory that a call used is freed
extern uint32_t dr_wall, dr_busy, dr_calls;        // for the log: microseconds of painting, of work for it on both cores, and the number of things drawn
