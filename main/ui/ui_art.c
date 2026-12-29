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
X(d0) X(d1) X(d2) X(d3) X(d4) X(n0) X(n1) X(n2) X(n3) X(n4) X(n5) X(d5) X(n6) X(d6) X(n7) X(d7) X(n8) X(d8) X(n9) X(d9) X(n10) X(d10) X(boot)
lv_image_dsc_t art_img[NAPP], art_boot;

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
extern const uint8_t _binary_g_cards_jpg_start[], _binary_g_cards_jpg_end[];
void art_cards(void *u)             // needs a big stack: run it with plat_work
{
    (void)u;
    int w, h; uint32_t *p = pic_argb(_binary_g_cards_jpg_start, _binary_g_cards_jpg_end - _binary_g_cards_jpg_start, &w, &h); if (!p) return;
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
/* One background per app is kept, for day or for night. Both would take 11 MB. When the look changes, the new ones are unpacked over the old ones. */
static volatile uint8_t is_[NAPP]; static volatile bool night_, busy_; static volatile int first_; volatile uint32_t art_rev;
static bool stale(int i) { return is_[i] != (night_ ? 2 : 1); }
void art_want(bool night, int first) { night_ = night; first_ = first; }
bool art_stale(void) { if (!busy_) for (int i = 0; i < NAPP; i++) if (stale(i)) return true; return false; }
void art_load_all(void)
{
#define G(n) { _binary_##n##_jpg_start, _binary_##n##_jpg_end }
    static const uint8_t *const F[2][NAPP][2] = { { G(d0), G(d1), G(d2), G(d3), G(d4), G(d5), G(d6), G(d7), G(d8), G(d9), G(d10) }, { G(n0), G(n1), G(n2), G(n3), G(n4), G(n5), G(n6), G(n7), G(n8), G(n9), G(n10) } };
    if (__atomic_test_and_set(&busy_, __ATOMIC_ACQUIRE)) return;
    for (int k = 0; k < NAPP; k++) {
        int i = (first_ + k) % NAPP; if (!stale(i)) continue;
        bool n = night_; load(&art_img[i], F[n][i][0], F[n][i][1]); is_[i] = n ? 2 : 1; art_rev++; k = -1;       // look again from the start: the wish may have changed
    }
    __atomic_clear(&busy_, __ATOMIC_RELEASE);
}
static volatile bool queued;
static void art_job(void *u) { (void)u; art_load_all(); queued = false; }
void art_ask(void) { if (!queued && art_stale()) { queued = true; plat_work(art_job, NULL); } }      // one at a time, so other jobs get their turn
bool pic_skin(const uint8_t *f, const uint8_t *end, uint16_t *out, int w, int h)      // the 3D board's surface
{
    void *work = malloc(4096 * 2); if (!work) return false;
    io_t io = { f, end, out, w, h }; JDEC jd; bool ok = jd_prepare(&jd, in_cb, work, 4096 * 2, &io) == JDR_OK && jd.width == w && jd.height == h && jd_decomp(&jd, out_cb, 0) == JDR_OK;
    free(work); return ok;
}
