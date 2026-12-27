// The board's app engine as WebAssembly, for handsDeveloper and for the checks on GitHub. Everything that belongs to the board (screen, fingers, clock, sound, saves) is replaced here.
#include "games/names.h"
#include "games/platform.h"
#include "apps/apps.h"
#include "games.h"
#include <emscripten.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define OUT EMSCRIPTEN_KEEPALIVE
double cost_fill, cost_mix, cost_scan;
uint16_t *g_scr; static uint16_t *b[2]; static uint32_t clock_, seed = 4321, frame_at; static touch_state_t T; static bool night_ = true; static char logs[4096], saved[4096]; static int nsaved, nlog, saves; static uint32_t rgba[800 * 480]; static int16_t snd[4096];
uint32_t plat_ms(void) { return clock_ + (app_ticks - frame_at) * HOOK / 5000; }        // about 5 million steps a second on the board
uint32_t plat_dice(void) { seed = seed * 1664525u + 1013904223u; return seed ^ seed >> 13; }
void plat_app_log(const char *s) { int n = strlen(s); if (nlog + n + 2 < (int)sizeof logs) { memcpy(logs + nlog, s, n); nlog += n; logs[nlog++] = '\n'; logs[nlog] = 0; } }
bool plat_night(void) { return night_; }
int plat_load_any(const char *k, void *d, size_t m) { int n = nsaved < (int)m ? nsaved : (int)m; memcpy(d, saved, n); return n; }
void plat_save(const char *k, const void *d, size_t n) { if (n <= sizeof saved) { memcpy(saved, d, n); nsaved = n; saves++; } }
void plat_get_touch(touch_state_t *t) { *t = T; }
void plat_present(void) { }
OUT void *hd_alloc(int n) { return malloc(n); }
OUT void hd_free(void *p) { free(p); }
OUT void hd_open(const uint8_t *p, int n, uint32_t dice, int night, uint32_t t0) { for (int i = 0; i < 2; i++) { if (!b[i]) b[i] = malloc(800 * 480 * 2); memset(b[i], 0x39, 800 * 480 * 2); } g_scr = b[0]; seed = dice; night_ = night; clock_ = t0; nlog = 0; logs[0] = 0; saves = 0; T.n = 0; frame_at = 0; game_snd_run(true); app_begin(p, n); }
OUT void hd_touch(int i, int x, int y) { if (i < 0) T.n = 0; else if (i < MAX_TOUCH) { T.x[i] = x / 2; T.y[i] = y / 2; if (T.n <= i) T.n = i + 1; } }
OUT int hd_step(int ms) { clock_ += ms; frame_at = app_ticks; g_scr = g_scr == b[0] ? b[1] : b[0]; cost_fill = cost_mix = cost_scan = 0; return app_step(); }
OUT int hd_steps(void) { return (app_ticks - frame_at) * HOOK; }
OUT double hd_cost(int k) { return k == 0 ? cost_fill : k == 1 ? cost_mix : cost_scan; }
OUT int hd_memory(void) { return app_memory(); }
OUT const char *hd_problem(void) { return app_problem(); }
OUT const char *hd_log(void) { return logs; }
OUT void hd_log_clear(void) { nlog = 0; logs[0] = 0; }
OUT int hd_saves(void) { return saves; }
OUT int hd_saved(void) { return nsaved; }
OUT char *hd_save_buf(void) { return saved; }
OUT void hd_set_saved(int n) { nsaved = n; }
OUT uint32_t *hd_picture(void) { for (int i = 0; i < 800 * 480; i++) { uint32_t c = g_scr[i], r = c >> 11, g = c >> 5 & 63, l = c & 31; rgba[i] = 0xFF000000u | (l << 3 | l >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2); } return rgba; }
OUT uint16_t *hd_raw(void) { return g_scr; }
OUT int16_t *hd_sound(int n) { if (n > 2048) n = 2048; memset(snd, 0, n * 4); game_snd_mix(snd, n, 44100); return snd; }
/* pictures */
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#pragma clang diagnostic ignored "-Wunused-function"
#include "media/stb_image.h"
void pic_free(void *p) { free(p); }
uint32_t *pic_argb(const uint8_t *f, int len, int *w, int *h) { int n; uint8_t *p = stbi_load_from_memory(f, len, w, h, &n, 4); if (p) for (int i = 0; i < *w * *h; i++) { uint8_t r = p[i * 4]; p[i * 4] = p[i * 4 + 2]; p[i * 4 + 2] = r; } return (uint32_t *)p; }
/* the few helpers of LVGL that its fonts need */
void lv_memset(void *d, uint8_t v, size_t n) { memset(d, v, n); }
void *lv_utils_bsearch(const void *key, const void *base, size_t n, size_t size, int (*cmp)(const void *, const void *))
{
    const char *m; for (; n; n >>= 1) { m = (const char *)base + (n >> 1) * size; int r = cmp(key, m); if (!r) return (void *)m; if (r > 0) { base = m + size; n--; } } return NULL;
}
