// Turns the picture inside a song into everything the player needs: a round cover, a thumbnail, a soft background and matching colours.
#include "media.h"
#include "../pics/pics.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lvgl.h"
#include "src/libs/tjpgd/tjpgd.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
static void *big_re(void *p, size_t o, size_t n) { void *q = BIG_ALLOC(n); if (q && p) { memcpy(q, p, o < n ? o : n); BIG_FREE(p); } return q; }
static void big_no(void *p) { if (p) BIG_FREE(p); }
#define STBI_MALLOC(n) BIG_ALLOC(n)
#define STBI_REALLOC_SIZED(p, o, n) big_re(p, o, n)
#define STBI_REALLOC(p, n) big_re(p, 0, n)
#define STBI_FREE(p) big_no(p)
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_MAX_DIMENSIONS 20000
#define STBI_NO_STDIO
#define STBI_NO_THREAD_LOCALS
#include "stb_image.h"
#pragma GCC diagnostic pop
#define SW 800
#define SH 480
#define HX 200                          // centre of the round cover on the player screen
#define HY 262

typedef struct { uint8_t *px; int w, h; } rgb_t;
typedef struct { const uint8_t *p, *end; rgb_t *o; int sc; } io_t;           // sc: each side is made 2^sc times smaller while decoding
#ifdef ESP_PLATFORM
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
static void breathe(void) { static int64_t last; int64_t t = esp_timer_get_time(); if (t - last > 250000) { vTaskDelay(1); last = esp_timer_get_time(); } }       // big photos take seconds: let the quiet tasks have a turn
#else
static void breathe(void) {}
#endif
static size_t in_cb(JDEC *j, uint8_t *b, size_t n) { breathe(); io_t *io = j->device; size_t l = io->end - io->p; if (n > l) n = l; if (b) memcpy(b, io->p, n); io->p += n; return n; }
static int out_cb(JDEC *j, void *bmp, JRECT *r)
{
    io_t *io = j->device; const uint8_t *s = bmp;
    if (io->sc) {                         // blocks start at multiples of 8, so every small pixel lies inside one block
        int sc = io->sc, f = 1 << sc, w = r->right - r->left + 1;
        for (int y = r->top; y <= r->bottom; y += f) for (int x = r->left; x <= r->right; x += f) {
            if ((x >> sc) >= io->o->w || (y >> sc) >= io->o->h) continue;
            uint32_t a = 0, b = 0, c = 0, n = 0;
            for (int j = y; j < y + f && j <= r->bottom; j++) { const uint8_t *p = s + ((j - r->top) * w + x - r->left) * 3; for (int i = x; i < x + f && i <= r->right; i++, p += 3) { a += p[2]; b += p[1]; c += p[0]; n++; } }
            uint8_t *d = io->o->px + ((y >> sc) * io->o->w + (x >> sc)) * 3; d[0] = a / n; d[1] = b / n; d[2] = c / n;
        }
        return 1;
    }
    for (int y = r->top; y <= r->bottom; y++) for (int x = r->left; x <= r->right; x++, s += 3)
        if (x < io->o->w && y < io->o->h) { uint8_t *d = io->o->px + (y * io->o->w + x) * 3; d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; }
    return 1;
}
uint8_t *pics_stb(const uint8_t *f, size_t n, int *w, int *h)
{
    int c; if (!stbi_info_from_memory(f, n, w, h, &c) || *w < 1 || *h < 1 || *w > 20000 || *h > 20000 || (uint64_t)*w * *h > 20000000 || !pics_room((size_t)*w * *h * 5) || (f[0] == 0xFF && !pics_room((size_t)*w * *h * 8))) return NULL;
    return stbi_load_from_memory(f, n, w, h, &c, 4);
}
static bool other(uint8_t *f, size_t n, int sw, int sh, rgb_t *o, int *rw, int *rh)       // everything that isn't an ordinary photo
{
    int w, h, a, b; uint8_t *p = pics_open(f, n, sw, sh, &w, &h, rw ? rw : &a, rh ? rh : &b); if (!p) return false;
    pics_flat(p, w * h); for (int i = 1; i < w * h; i++) { uint8_t *d = p + i * 3; const uint8_t *q = p + i * 4; uint8_t r = q[0], g = q[1], l = q[2]; d[0] = r; d[1] = g; d[2] = l; }
    o->px = p; o->w = w; o->h = h; return true;
}
static bool decode(const track_t *t, rgb_t *o)
{
    memset(o, 0, sizeof *o);
    if (t->cover_len < 64 || t->cover_len > 6000000) return false;
    uint8_t *f = BIG_ALLOC(t->cover_len + 1);
    FILE *h = fopen(t->path, "rb");
    size_t got = 0;
    if (f && h) {
        fseek(h, t->cover_off, SEEK_SET);
        while (got < t->cover_len) { size_t w = t->cover_len - got, k = fread(f + got, 1, w > 16384 ? 16384 : w, h); if (!k) break; got += k; }     // small bites, so music keeps flowing
    }
    if (h) fclose(h);
    bool ok = false;
    if (got == t->cover_len && f[0] == 0xFF) {
        void *w = malloc(8192); JDEC jd; io_t io = { f, f + got, o };
        if (w && jd_prepare(&jd, in_cb, w, 8192, &io) == JDR_OK && jd.width >= 16 && jd.height >= 16) {
            int sc = 0; while (sc < 3 && (jd.width >> (sc + 1)) >= 300 && (jd.height >> (sc + 1)) >= 300) sc++;
            o->w = jd.width >> sc; o->h = jd.height >> sc;
            if ((uint32_t)o->w * o->h < 4000000 && (o->px = BIG_ALLOC(o->w * o->h * 3))) ok = (io.sc = sc, jd_decomp(&jd, out_cb, 0)) == JDR_OK;
        }
        free(w);
    }
    if (!ok && got == t->cover_len) { if (o->px) { BIG_FREE(o->px); o->px = NULL; } ok = other(f, got, 300, 300, o, NULL, NULL); }       // PNG and the rest, and the JPEG kind the small decoder can't read
    if (f) BIG_FREE(f);
    if (!ok && o->px) { BIG_FREE(o->px); o->px = NULL; }
    return ok;
}
/* colours in, colours out: h 0..1535, s and v 0..255 */
static void hsv(uint8_t r, uint8_t g, uint8_t b, int *h, int *s, int *v)
{
    int mx = r > g ? r : g, mn = r < g ? r : g; if (b > mx) mx = b; if (b < mn) mn = b;
    int d = mx - mn; *v = mx; *s = mx ? d * 255 / mx : 0;
    if (!d) { *h = 0; return; }
    int x = mx == r ? (g - b) * 256 / d : mx == g ? 512 + (b - r) * 256 / d : 1024 + (r - g) * 256 / d;
    *h = (x + 1536) % 1536;
}
static uint32_t rgb(int h, int s, int v)
{
    h = (h + 1536) % 1536; int k = h >> 8, f = h & 255;
    int p = v * (255 - s) / 255, q = v * (255 - s * f / 255) / 255, t = v * (255 - s * (255 - f) / 255) / 255;
    int r[] = { v, q, p, p, t, v }, g[] = { t, v, v, q, p, p }, b[] = { p, p, t, v, v, q };
    return (uint32_t)r[k] << 16 | g[k] << 8 | b[k];
}
static void drawn(const track_t *t, rgb_t *o)       // songs without a picture get a record of their own colour
{
    uint32_t z = 5381; for (const char *p = t->title; *p; p++) z = z * 33 + (uint8_t)*p;
    int h = z % 1536, N = 240;
    o->w = o->h = N; o->px = BIG_ALLOC(N * N * 3);
    if (!o->px) return;
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
        float dx = x - N / 2 + .5f, dy = y - N / 2 + .5f, r = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx);
        float sh = .5f + .5f * powf(fabsf(cosf(a + .7f)), 6), v; int s = 200, hh = h + (int)(dy * .9f);
        if (r < 38) v = r < 6 ? 25 : 235; else { v = 38 + 70 * sh + 10 * sinf(r * 1.5f); s = 150; }
        uint32_t c = rgb(hh, s, v); uint8_t *d = o->px + (y * N + x) * 3; d[0] = c >> 16; d[1] = c >> 8; d[2] = c;
    }
}
static void trim_bars(const rgb_t *s, int *x0, int *y0, int *x1, int *y1)       // video stills often come with black bars
{
    #define DARK(px) ((px)[0] + (px)[1] + (px)[2] < 54)
    int a = 0, b = s->h - 1, c = 0, d = s->w - 1;
    for (int k = 0; k < 4; k++) for (;;) {
        bool row = k < 2; int i = k == 0 ? a : k == 1 ? b : k == 2 ? c : d, n = row ? s->w : s->h, dk = 0;
        for (int j = 0; j < n; j += 3) dk += DARK(s->px + (row ? i * s->w + j : j * s->w + i) * 3);
        if (dk * 3 < n * 97 / 100) break;
        if (k == 0) { if (++a > s->h * 2 / 5) { a = 0; break; } } else if (k == 1) { if (--b < s->h * 3 / 5) { b = s->h - 1; break; } }
        else if (k == 2) { if (++c > s->w * 2 / 5) { c = 0; break; } } else if (--d < s->w * 3 / 5) { d = s->w - 1; break; }
    }
    if (a) a += 2;
    if (b < s->h - 1) b -= 2;
    *x0 = c; *y0 = a; *x1 = d + 1; *y1 = b + 1;
}
static void shrink(const rgb_t *s, int x0, int y0, int w, int h, uint8_t *o, int ow, int oh)      // average of every source pixel
{
    for (int y = 0; y < oh; y++) {
        int a = y0 + y * h / oh, b = y0 + (y + 1) * h / oh; if (b <= a) b = a + 1; if (b > s->h) b = s->h;
        for (int x = 0; x < ow; x++, o += 3) {
            int c = x0 + x * w / ow, d = x0 + (x + 1) * w / ow; if (d <= c) d = c + 1; if (d > s->w) d = s->w;
            uint32_t r = 0, g = 0, bl = 0, n = 0;
            for (int j = a; j < b; j++) { const uint8_t *p = s->px + (j * s->w + c) * 3; for (int i = c; i < d; i++, p += 3) { r += p[0]; g += p[1]; bl += p[2]; n++; } }
            if (!n) n = 1;
            o[0] = r / n; o[1] = g / n; o[2] = bl / n;
        }
    }
}
static void colours(const uint8_t *p, int n, cover_t *c)
{
    uint32_t w[24] = {0}, sm[24] = {0}, tot = 0;
    for (int i = 0; i < n; i++, p += 3) {
        int h, s, v; hsv(p[0], p[1], p[2], &h, &s, &v);
        uint32_t k = (uint32_t)s * v / 255; if (s < 50 || v < 45) continue;
        w[h / 64] += k; sm[h / 64] += k * (s >> 2); tot += k;
    }
    if (tot < (uint32_t)n * 3) { c->c1 = 0x7FB0FF; c->c2 = 0xC58BFF; c->c3 = 0x6FE3E1; return; }     // black and white cover
    int a = 0, b = -1;
    #define W(i) (w[(i + 23) % 24] / 2 + w[i] + w[(i + 1) % 24] / 2)
    for (int i = 1; i < 24; i++) if (W(i) > W(a)) a = i;
    for (int i = 0; i < 24; i++) { int d = abs(i - a); if (d > 12) d = 24 - d; if (d >= 4 && w[i] > tot / 40 && (b < 0 || W(i) > W(b))) b = i; }
    int h1 = a * 64 + 32, h2 = b < 0 ? h1 + 220 : b * 64 + 32;
    c->c1 = rgb(h1, 165, 255); c->c2 = rgb(h2, 170, 255);
    int d = (h2 - h1 + 1536 + 768) % 1536 - 768;
    c->c3 = rgb(abs(d) > 500 ? h1 - 170 : h1 - (d > 0 ? 240 : -240), 150, 255);
}
static int edge(float d) { return d <= -.5f ? 255 : d >= .5f ? 0 : (int)((.5f - d) * 255); }
static void backdrop(const uint8_t *small, cover_t *c)       // 20x12 grid, smoothed up to the whole screen
{
    enum { GW = 20, GH = 12 };
    static const uint8_t B[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };
    float (*g)[GW][3] = malloc(sizeof(float) * GH * GW * 3), (*q)[GW][3] = malloc(sizeof(float) * GH * GW * 3), (*row)[3] = BIG_ALLOC(sizeof(float) * GH * SW * 3);
    if (!g || !q || !row) { free(g); free(q); if (row) BIG_FREE(row); return; }
    for (int i = 0; i < GW * GH * 3; i++) ((float *)g)[i] = small[i];
    for (int p = 0; p < 3; p++) {
        for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) for (int k = 0; k < 3; k++) {
            float s = 0, n = 0;
            for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) if (x + i >= 0 && x + i < GW && y + j >= 0 && y + j < GH) { s += g[y + j][x + i][k]; n++; }
            q[y][x][k] = s / n;
        }
        memcpy(g, q, sizeof(float) * GH * GW * 3);
    }
    #define SPL(f, a, b, c) float a = .5f * (1 - f) * (1 - f), c = .5f * f * f, b = 1 - a - c
    #define CL(v, m) ((v) < 0 ? 0 : (v) > (m) ? (m) : (v))
    for (int x = 0; x < SW; x++) {
        float u = (x + .5f) * GW / SW; int i = (int)u; float f = u - i; SPL(f, a, b, d);
        for (int y = 0; y < GH; y++) for (int k = 0; k < 3; k++) row[y * SW + x][k] = a * g[y][CL(i - 1, GW - 1)][k] + b * g[y][i][k] + d * g[y][CL(i + 1, GW - 1)][k];
    }
    float r1 = c->c1 >> 16, g1 = c->c1 >> 8 & 255, b1 = c->c1 & 255;
    for (int y = 0; y < SH; y++) {
        float u = (y + .5f) * GH / SH; int i = (int)u; float f = u - i; SPL(f, a, b, d);
        const float (*p0)[3] = &row[CL(i - 1, GH - 1) * SW], (*p1)[3] = &row[i * SW], (*p2)[3] = &row[CL(i + 1, GH - 1) * SW];
        float vy = (y - 215.f) / 300.f; vy = 1 - .42f * vy * vy;
        for (int x = 0; x < SW; x++) {
            float dx = x - HX, dy = y - HY, r2 = dx * dx + dy * dy, gl = 0;
            if (r2 < 250 * 250) { float z = 1 - r2 / (250.f * 250.f); gl = .20f * z * z; }              // light behind the cover
            float dim = .40f * vy, o[3];
            for (int k = 0; k < 3; k++) o[k] = (a * p0[x][k] + b * p1[x][k] + d * p2[x][k]) * dim;
            float l = o[0] * .3f + o[1] * .59f + o[2] * .11f, m = l > 62 ? 62 / l : 1;                 // never too bright for white text
            o[0] = o[0] * m + 5 + r1 * gl; o[1] = o[1] * m + 6 + g1 * gl; o[2] = o[2] * m + 9 + b1 * gl;
            if (r2 > 156 * 156 && r2 < 160 * 160) { float e = 1 - fabsf(sqrtf(r2) - 158); if (e > 0) for (int k = 0; k < 3; k++) o[k] += 16 * e; }     // thin glass ring
            int e = B[y & 3][x & 3], R = o[0] + e * .5f, G = o[1] + e * .25f, Bl = o[2] + e * .5f;
            c->back[y * SW + x] = (R > 255 ? 31 : R >> 3) << 11 | (G > 255 ? 63 : G >> 2) << 5 | (Bl > 255 ? 31 : Bl >> 3);
        }
    }
    free(g); free(q); BIG_FREE(row);
}
bool cover_make(const track_t *t, cover_t *c)
{
    if (!c->round) c->round = BIG_ALLOC(COVER_D * COVER_D * 4);
    if (!c->thumb) c->thumb = BIG_ALLOC(THUMB_D * THUMB_D * 4);
    if (!c->back) c->back = BIG_ALLOC(SW * SH * 2);
    uint8_t *s = BIG_ALLOC(COVER_D * COVER_D * 3);
    rgb_t im;
    if (!c->round || !c->thumb || !c->back || !s) { if (s) BIG_FREE(s); return false; }
    if (!decode(t, &im)) drawn(t, &im);
    if (!im.px) { BIG_FREE(s); return false; }
    int x0, y0, x1, y1; trim_bars(&im, &x0, &y0, &x1, &y1);
    int w = x1 - x0, h = y1 - y0, q = w < h ? w : h, cx = x0 + (w - q) / 2, cy = y0 + (h - q) / 2;
    shrink(&im, cx, cy, q, q, s, COVER_D, COVER_D);
    colours(s, COVER_D * COVER_D, c);
    float m = (COVER_D - 1) / 2.f;
    for (int y = 0; y < COVER_D; y++) for (int x = 0; x < COVER_D; x++) {
        const uint8_t *p = s + (y * COVER_D + x) * 3; float dx = x - m, dy = y - m, r = sqrtf(dx * dx + dy * dy);
        int R = p[0], G = p[1], B = p[2];
        float e = r - (COVER_D / 2 - 5); if (e > 0) { float lit = (.25f + .75f * fabsf((dx + dy) / (r * 1.4143f))) * 150 * (e > 3 ? 1 : e / 3); R += (255 - R) * lit / 255; G += (255 - G) * lit / 255; B += (255 - B) * lit / 255; }     // glass rim
        c->round[y * COVER_D + x] = (uint32_t)edge(r - (COVER_D / 2.f - 1)) << 24 | R << 16 | G << 8 | B;
    }
    shrink(&im, cx, cy, q, q, s, THUMB_D, THUMB_D);
    for (int y = 0; y < THUMB_D; y++) for (int x = 0; x < THUMB_D; x++) {
        const uint8_t *p = s + (y * THUMB_D + x) * 3; const float R = 18, H = THUMB_D / 2.f;
        float dx = fabsf(x + .5f - H) - (H - R), dy = fabsf(y + .5f - H) - (H - R), d = dx > 0 && dy > 0 ? sqrtf(dx * dx + dy * dy) - R : (dx > dy ? dx : dy) - R;
        c->thumb[y * THUMB_D + x] = (uint32_t)edge(d + .5f) << 24 | p[0] << 16 | p[1] << 8 | p[2];
    }
    int bw = w, bh = w * SH / SW; if (bh > h) { bh = h; bw = h * SW / SH; }
    shrink(&im, x0 + (w - bw) / 2, y0 + (h - bh) / 2, bw, bh, s, 20, 12);
    backdrop(s, c);
    BIG_FREE(s); BIG_FREE(im.px);
    return true;
}
/* small helpers for artwork built into the app */
void pic_free(void *p) { big_no(p); }
uint8_t *pic_gray(const uint8_t *f, int len, int *w, int *h) { int n; return stbi_load_from_memory(f, len, w, h, &n, 1); }
bool pic_unzip(const uint8_t *z, int zn, void *out, int n) { return stbi_zlib_decode_buffer(out, n, (const char *)z, zn) == n; }      // zlib, not only for pictures
uint32_t *pic_argb(const uint8_t *f, int len, int *w, int *h)
{
    int n; uint8_t *p = stbi_load_from_memory(f, len, w, h, &n, 4);
    if (p) for (int i = 0; i < *w * *h; i++) { uint8_t r = p[i * 4]; p[i * 4] = p[i * 4 + 2]; p[i * 4 + 2] = r; }
    return (uint32_t *)p;
}
/* ---- pictures from files, fitted to the screen ---- */
static int turn_of(const uint8_t *f, size_t n)              // phones save photos sideways and note which way is up: 1, 3, 6 or 8
{
    size_t i = 2;
    while (i + 4 < n && f[i] == 0xFF && f[i + 1] != 0xDA) {
        size_t l = f[i + 2] << 8 | f[i + 3];
        if (f[i + 1] == 0xE1 && l > 16 && i + 2 + l <= n && !memcmp(f + i + 4, "Exif\0\0", 6)) {
            const uint8_t *t = f + i + 10; size_t m = l - 8; bool le = t[0] == 'I';
            #define U16(o) ((o) + 2 <= m ? le ? t[o] | t[(o) + 1] << 8 : t[o] << 8 | t[(o) + 1] : 0)
            size_t d = le ? U16(4) | (size_t)U16(6) << 16 : (size_t)U16(4) << 16 | U16(6); if (d > m) return 1;
            for (int k = 0, c = U16(d); k < c && d + 2 + k * 12 + 12 <= m; k++) if (U16(d + 2 + k * 12) == 0x112) return U16(d + 2 + k * 12 + 8);
            return 1;
        }
        i += 2 + l;
    }
    return 1;
}
bool pic_file(const char *path, uint16_t *out, int *rw, int *rh)
{
    FILE *h = fopen(path, "rb"); if (!h) return false;
    fseek(h, 0, SEEK_END); long len = ftell(h); fseek(h, 0, SEEK_SET);
    uint8_t *f = len >= 16 && len <= 20000000 && pics_room(len + 1) ? BIG_ALLOC(len + 1) : NULL; long got = 0; rgb_t o = { 0 }; bool ok = false; int turn = 1;
    while (f && got < len) { size_t w = len - got, k = fread(f + got, 1, w > 16384 ? 16384 : w, h); if (!k) break; got += k; }
    fclose(h);
    if (!f || got != len) { if (f) BIG_FREE(f); return false; }
    if (f[0] == 0xFF && f[1] == 0xD8) {
        turn = turn_of(f, len);
        void *w = malloc(8192); JDEC jd; io_t io = { f, f + len, &o };
        if (w && jd_prepare(&jd, in_cb, w, 8192, &io) == JDR_OK && jd.width && jd.height) {
            bool side = turn >= 5; int aw = side ? SH : SW, ah = side ? SW : SH, sc = 0;
            while (sc < 3 && ((jd.width >> (sc + 1)) >= aw || (jd.height >> (sc + 1)) >= ah)) sc++;         // never smaller than it will be shown
            *rw = side ? jd.height : jd.width; *rh = side ? jd.width : jd.height;
            o.w = jd.width >> sc; o.h = jd.height >> sc;
            if (o.w && o.h && (uint32_t)o.w * o.h <= 2600000 && (o.px = BIG_ALLOC(o.w * o.h * 3))) ok = (io.sc = sc, jd_decomp(&jd, out_cb, 0)) == JDR_OK;
        }
        free(w);
    }
    if (!ok) {
        if (o.px) { BIG_FREE(o.px); o.px = NULL; }
        bool side = turn >= 5; int a, b; if ((ok = other(f, len, side ? SH : SW, side ? SW : SH, &o, &a, &b))) { *rw = side ? b : a; *rh = side ? a : b; }
    }
    BIG_FREE(f);
    breathe();
    if (ok) {
        bool side = turn >= 5; int sw = side ? o.h : o.w, sh = side ? o.w : o.h, w = SW, hh = SW * sh / sw; if (hh > SH) { hh = SH; w = SH * sw / sh; }
        if (w > sw * 3 || hh > sh * 3) { w = sw * 3; hh = sh * 3; }                                       // tiny pictures stay small instead of turning to mush
        if (w < 1) w = 1;
        if (hh < 1) hh = 1;
        int bw = side ? hh : w, bh = side ? w : hh; uint8_t *b = BIG_ALLOC(bw * bh * 3);
        if (b) {
            if (bw <= o.w) shrink(&o, 0, 0, o.w, o.h, b, bw, bh);
            else for (int y = 0; y < bh; y++) {                                                            // small picture: soft enlargement
                int fy = LV_CLAMP(0, (int)(((int64_t)(2 * y + 1) * o.h * 128) / bh) - 128, (o.h - 1) * 256), y0 = fy >> 8, y1 = LV_MIN(y0 + 1, o.h - 1); fy &= 255;
                for (int x = 0; x < bw; x++) {
                    int fx = LV_CLAMP(0, (int)(((int64_t)(2 * x + 1) * o.w * 128) / bw) - 128, (o.w - 1) * 256), x0 = fx >> 8, x1 = LV_MIN(x0 + 1, o.w - 1); fx &= 255;
                    for (int c = 0; c < 3; c++) b[(y * bw + x) * 3 + c] = ((o.px[(y0 * o.w + x0) * 3 + c] * (256 - fx) + o.px[(y0 * o.w + x1) * 3 + c] * fx) * (256 - fy) + (o.px[(y1 * o.w + x0) * 3 + c] * (256 - fx) + o.px[(y1 * o.w + x1) * 3 + c] * fx) * fy) >> 16;
                }
            }
            static const uint8_t D[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };
            memset(out, 0, SW * SH * 2); int x0 = (SW - w) / 2, y0 = (SH - hh) / 2;
            breathe();
            for (int y = 0; y < hh; y++) for (int x = 0; x < w; x++) {
                int u = x, v = y, t = LV_CLAMP(0, 160 - y - y0, 80), lit = 256 - t * 180 / 80;           // darker towards the top, where the name and the status bar are
                if (turn == 3) { u = bw - 1 - x; v = bh - 1 - y; } else if (turn == 6 || turn == 5) { u = y; v = bh - 1 - x; } else if (turn == 8 || turn == 7) { u = bw - 1 - y; v = x; }
                const uint8_t *p = b + (v * bw + u) * 3; int q = D[y & 3][x & 3], r = (p[0] * lit >> 8) + q / 2, g = (p[1] * lit >> 8) + q / 4, l = (p[2] * lit >> 8) + q / 2;
                out[(y + y0) * SW + x + x0] = (r > 255 ? 255 : r) >> 3 << 11 | (g > 255 ? 255 : g) >> 2 << 5 | (l > 255 ? 255 : l) >> 3;
            }
            BIG_FREE(b);
        } else ok = false;
    }
    if (o.px) BIG_FREE(o.px);
    return ok;
}
bool pic_small(const uint8_t *f, size_t n, uint16_t *out, int w, int h)      // one picture of a video, cut to fill w x h
{
    rgb_t o = { 0 }; void *k = malloc(8192); JDEC jd; io_t io = { f, f + n, &o }; bool ok = false;
    if (k && jd_prepare(&jd, in_cb, k, 8192, &io) == JDR_OK && jd.width >= 16 && jd.height >= 16) {
        int sc = 0; while (sc < 3 && (jd.width >> (sc + 1)) >= w && (jd.height >> (sc + 1)) >= h) sc++;
        o.w = jd.width >> sc; o.h = jd.height >> sc; if ((o.px = BIG_ALLOC(o.w * o.h * 3))) ok = (io.sc = sc, jd_decomp(&jd, out_cb, 0)) == JDR_OK;
    }
    free(k); uint8_t *b = ok ? BIG_ALLOC(w * h * 3) : NULL;
    if (b) {
        int cw = o.w, ch = o.w * h / w; if (ch > o.h) { ch = o.h; cw = o.h * w / h; }
        shrink(&o, (o.w - cw) / 2, (o.h - ch) / 2, cw, ch, b, w, h);
        for (int i = 0; i < w * h; i++) { const uint8_t *p = b + i * 3; out[i] = p[0] >> 3 << 11 | p[1] >> 2 << 5 | p[2] >> 3; }
        BIG_FREE(b);
    } else ok = false;
    if (o.px) BIG_FREE(o.px);
    return ok;
}
