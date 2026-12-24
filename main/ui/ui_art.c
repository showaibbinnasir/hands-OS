// Backgrounds are stored as JPEG and unpacked once into memory, dithered to the panel's 16-bit colour so gradients stay smooth.
#include "ui.h"
#include "../games.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "src/libs/tjpgd/tjpgd.h"
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#define BIGALLOC(n) heap_caps_aligned_alloc(64, (n), MALLOC_CAP_SPIRAM)
#else
#define BIGALLOC(n) aligned_alloc(64, ((n) + 63) & ~63u)
#endif
#define AW 848
#define AH 480
#define X(n) extern const uint8_t _binary_##n##_jpg_start[], _binary_##n##_jpg_end[];
X(d0) X(d1) X(d2) X(d3) X(d4) X(n0) X(n1) X(n2) X(n3) X(n4) X(n5) X(d5) X(boot)
lv_image_dsc_t art_img[2][NAPP], art_boot;

typedef struct { const uint8_t *p, *end; uint16_t *out; int w, h; } io_t;
static size_t in_cb(JDEC *jd, uint8_t *b, size_t n)
{
    io_t *io = jd->device;
    size_t left = io->end - io->p;
    if (n > left) n = left;
    if (b) memcpy(b, io->p, n);
    io->p += n;
    return n;
}
static int out_cb(JDEC *jd, void *bmp, JRECT *r)
{
    static const uint8_t B[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };
    io_t *io = jd->device;
    const uint8_t *s = bmp;                          // LVGL's decoder hands out B,G,R
    for (int y = r->top; y <= r->bottom; y++) {
        uint16_t *d = io->out + y * io->w + r->left;
        for (int x = r->left; x <= r->right; x++, s += 3) {
            int k = B[y & 3][x & 3];
            int b = s[0] + (k >> 1), g = s[1] + (k >> 2), rr = s[2] + (k >> 1);
            if (b > 255) b = 255;
            if (g > 255) g = 255;
            if (rr > 255) rr = 255;
            *d++ = (uint16_t)((rr >> 3) << 11 | (g >> 2) << 5 | b >> 3);
        }
    }
    return 1;
}
static void load_w(lv_image_dsc_t *d, const uint8_t *a, const uint8_t *e, int AW_)
{
    uint16_t *px = d->data ? (uint16_t *)d->data : BIGALLOC(AW_ * AH * 2);
    void *work = malloc(4096 * 2);
    if (!px || !work) { free(work); if (px != (uint16_t *)d->data) free(px); return; }
    if (!d->data) memset(px, 0, AW_ * AH * 2);
    io_t io = { a, e, px, AW_, AH };
    JDEC jd;
    if (jd_prepare(&jd, in_cb, work, 4096 * 2, &io) == JDR_OK) jd_decomp(&jd, out_cb, 0);
    free(work);
    d->header.magic = LV_IMAGE_HEADER_MAGIC;
    d->header.cf = LV_COLOR_FORMAT_RGB565;
    d->header.w = AW_; d->header.h = AH; d->header.stride = AW_ * 2;
    d->data_size = AW_ * AH * 2;
    d->data = (const uint8_t *)px;
}
static void load(lv_image_dsc_t *d, const uint8_t *a, const uint8_t *e) { load_w(d, a, e, AW); }
void art_slide(lv_image_dsc_t *d, const uint8_t *a, const uint8_t *e) { load_w(d, a, e, SW); }
void art_slide_free(lv_image_dsc_t *d) { free((void *)d->data); d->data = NULL; }
/* the row of games: one strip of pictures, each with rounded corners */
lv_image_dsc_t art_game[NGAME];
uint32_t *pic_argb(const uint8_t *f, int len, int *w, int *h);
extern const uint8_t _binary_g_cards_png_start[], _binary_g_cards_png_end[];
void art_cards(void *u)             // needs a big stack: run it with plat_work
{
    (void)u;
    int w, h; uint32_t *p = pic_argb(_binary_g_cards_png_start, _binary_g_cards_png_end - _binary_g_cards_png_start, &w, &h); if (!p) return;
    int cw = w / NGAME; const float R = 16;
    for (int i = 0; i < NGAME; i++) {
        for (int y = 0; y < h; y++) for (int x = 0; x < cw; x++) {
            float dx = x < R ? R - x - .5f : x >= cw - R ? x - (cw - R) + .5f : 0, dy = y < R ? R - y - .5f : y >= h - R ? y - (h - R) + .5f : 0, e = R - sqrtf(dx * dx + dy * dy) + .5f;
            if (dx > 0 && dy > 0 && e < 1) { uint32_t *q = &p[y * w + i * cw + x]; *q = (*q & 0xFFFFFF) | (uint32_t)((e < 0 ? 0 : e) * 255) << 24; }
        }
        art_game[i] = (lv_image_dsc_t){ .header = { .cf = LV_COLOR_FORMAT_ARGB8888, .w = cw, .h = h, .stride = w * 4 }, .data_size = w * h * 4, .data = (const uint8_t *)(p + i * cw) };
        __sync_synchronize(); art_game[i].header.magic = LV_IMAGE_HEADER_MAGIC;
    }
}
void art_load_boot(void) { load(&art_boot, _binary_boot_jpg_start, _binary_boot_jpg_end); }
void art_load_all(void)
{
#define G(t, i, n) load(&art_img[t][i], _binary_##n##_jpg_start, _binary_##n##_jpg_end);
    G(1, 0, n0) G(0, 0, d0) G(1, 1, n1) G(1, 2, n2) G(1, 3, n3) G(1, 4, n4) G(1, 5, n5) G(0, 1, d1) G(0, 2, d2) G(0, 3, d3) G(0, 4, d4) G(0, 5, d5)
}
