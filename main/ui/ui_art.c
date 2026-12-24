// Backgrounds are stored as JPEG and unpacked once into memory, dithered to the panel's 16-bit colour so gradients stay smooth.
#include "ui.h"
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
X(d0) X(d1) X(d2) X(d3) X(d4) X(n0) X(n1) X(n2) X(n3) X(n4) X(boot)
lv_image_dsc_t art_img[2][NAPP], art_boot;

typedef struct { const uint8_t *p, *end; uint16_t *out; } io_t;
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
        uint16_t *d = io->out + y * AW + r->left;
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
static void load(lv_image_dsc_t *d, const uint8_t *a, const uint8_t *e)
{
    uint16_t *px = BIGALLOC(AW * AH * 2);
    void *work = malloc(4096 * 2);
    if (!px || !work) { free(work); return; }
    memset(px, 0, AW * AH * 2);
    io_t io = { a, e, px };
    JDEC jd;
    if (jd_prepare(&jd, in_cb, work, 4096 * 2, &io) == JDR_OK) jd_decomp(&jd, out_cb, 0);
    free(work);
    d->header.magic = LV_IMAGE_HEADER_MAGIC;
    d->header.cf = LV_COLOR_FORMAT_RGB565;
    d->header.w = AW; d->header.h = AH; d->header.stride = AW * 2;
    d->data_size = AW * AH * 2;
    d->data = (const uint8_t *)px;
}
void art_load_boot(void) { load(&art_boot, _binary_boot_jpg_start, _binary_boot_jpg_end); }
void art_load_all(void)
{
#define G(t, i, n) load(&art_img[t][i], _binary_##n##_jpg_start, _binary_##n##_jpg_end);
    G(1, 0, n0) G(0, 0, d0) G(1, 1, n1) G(1, 2, n2) G(1, 3, n3) G(1, 4, n4) G(0, 1, d1) G(0, 2, d2) G(0, 3, d3) G(0, 4, d4)
}
