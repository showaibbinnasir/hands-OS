// Turns the picture inside a song into everything the player needs: a round cover, a thumbnail, a soft background and matching colours.
#include "media.h"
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
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_THREAD_LOCALS
#include "stb_image.h"
#pragma GCC diagnostic pop
#define SW 800
#define SH 480
#define HX 200                          // centre of the round cover on the player screen
#define HY 262

typedef struct { uint8_t *px; int w, h; } rgb_t;
typedef struct { const uint8_t *p, *end; rgb_t *o; } io_t;
static size_t in_cb(JDEC *j, uint8_t *b, size_t n) { io_t *io = j->device; size_t l = io->end - io->p; if (n > l) n = l; if (b) memcpy(b, io->p, n); io->p += n; return n; }
static int out_cb(JDEC *j, void *bmp, JRECT *r)
{
    io_t *io = j->device; const uint8_t *s = bmp;
    for (int y = r->top; y <= r->bottom; y++) for (int x = r->left; x <= r->right; x++, s += 3)
        if (x < io->o->w && y < io->o->h) { uint8_t *d = io->o->px + (y * io->o->w + x) * 3; d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; }
    return 1;
}
static bool decode(const track_t *t, rgb_t *o)
{
    memset(o, 0, sizeof *o);
    if (t->cover_len < 64 || t->cover_len > 6000000) return false;
    uint8_t *f = BIG_ALLOC(t->cover_len);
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
            if ((uint32_t)o->w * o->h < 4000000 && (o->px = BIG_ALLOC(o->w * o->h * 3))) ok = jd_decomp(&jd, out_cb, sc) == JDR_OK;
        }
        free(w);
    }
    if (!ok && got == t->cover_len) {       // PNG, and the JPEG kind the small decoder can't read
        int w, hh, n;
        if (o->px) { BIG_FREE(o->px); o->px = NULL; }
        if (stbi_info_from_memory(f, got, &w, &hh, &n) && w >= 16 && hh >= 16 && w <= 4000 && hh <= 4000 && w * hh <= 2300000 && (o->px = stbi_load_from_memory(f, got, &w, &hh, &n, 3))) { o->w = w; o->h = hh; ok = true; }
    }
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
uint32_t *pic_argb(const uint8_t *f, int len, int *w, int *h)
{
    int n; uint8_t *p = stbi_load_from_memory(f, len, w, h, &n, 4);
    if (p) for (int i = 0; i < *w * *h; i++) { uint8_t r = p[i * 4]; p[i * 4] = p[i * 4 + 2]; p[i * 4 + 2] = r; }
    return (uint32_t *)p;
}
