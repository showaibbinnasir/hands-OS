#include "pics.h"
#include "../media/media.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "src/webp/decode.h"
#ifdef ESP_PLATFORM
#include "miniz.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
static void breathe(void) { static int64_t last; int64_t t = esp_timer_get_time(); if (t - last > 250000) { vTaskDelay(1); last = esp_timer_get_time(); } }
bool pics_room(size_t n) { return heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) > n && heap_caps_get_free_size(MALLOC_CAP_SPIRAM) > n + (2u << 20); }
#else
#include "miniz.h"
static void breathe(void) {}
bool pics_room(size_t n) { return n < 14u << 20; }
#endif
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvg.h"
#include "nanosvgrast.h"
#define BE32(p) ((uint32_t)(p)[0] << 24 | (p)[1] << 16 | (p)[2] << 8 | (p)[3])
#define LE32(p) ((uint32_t)(p)[3] << 24 | (p)[2] << 16 | (p)[1] << 8 | (p)[0])
#define LE16(p) ((p)[0] | (p)[1] << 8)
#define SIDE_MAX 30000

/* ---- rows go in one after the other, a smaller picture comes out ---- */
typedef struct { int w, h, k, ow, oh, y, rows; uint32_t *sum; uint8_t *out; } sink_t;
static bool sink_open(sink_t *s, int w, int h, int sw, int sh)
{
    memset(s, 0, sizeof *s); if (w < 1 || h < 1 || w > SIDE_MAX || h > SIDE_MAX) return false;
    int k = 1; while (w / (k + 1) >= sw || h / (k + 1) >= sh) k++;
    s->w = w; s->h = h; s->k = k; s->ow = (w + k - 1) / k; s->oh = (h + k - 1) / k;
    size_t n = (size_t)s->ow * s->oh * 4; if (!pics_room(n)) return false;
    s->out = BIG_ALLOC(n); s->sum = BIG_ALLOC(s->ow * 16); if (s->out && s->sum) return true;
    if (s->out) BIG_FREE(s->out);
    if (s->sum) BIG_FREE(s->sum);
    s->out = NULL; s->sum = NULL; return false;
}
static void sink_row(sink_t *s, const uint8_t *p)          // w pixels, 4 bytes each
{
    if (s->y >= s->h) return;
    int oy = s->y / s->k; uint8_t *o = s->out + (size_t)oy * s->ow * 4;
    if (s->k == 1) memcpy(o, p, s->w * 4);
    else {
        uint32_t *q = s->sum; for (int x = 0; x < s->w; q += 4) for (int i = 0; i < s->k && x < s->w; i++, x++, p += 4) { uint32_t a = p[3]; q[0] += p[0] * a; q[1] += p[1] * a; q[2] += p[2] * a; q[3] += a; }
        if (++s->rows == s->k || s->y == s->h - 1) {
            q = s->sum; for (int x = 0; x < s->ow; x++, q += 4, o += 4) { int c = x == s->ow - 1 ? s->w - x * s->k : s->k; uint32_t a = q[3]; if (a) { o[0] = q[0] / a; o[1] = q[1] / a; o[2] = q[2] / a; } o[3] = a / (c * s->rows); }
            memset(s->sum, 0, s->ow * 16); s->rows = 0;
        }
    }
    s->y++; if (!(s->y & 15)) breathe();
}
static uint8_t *sink_done(sink_t *s, bool ok, int *w, int *h, int *rw, int *rh)
{
    if (s->sum) BIG_FREE(s->sum);
    if (!ok) { if (s->out) BIG_FREE(s->out); return NULL; }
    *w = s->ow; *h = s->oh; *rw = s->w; *rh = s->h; return s->out;
}

/* ---- zlib in pieces ---- */
typedef struct { tinfl_decompressor d; uint8_t win[TINFL_LZ_DICT_SIZE]; size_t at; } zip_t;
typedef bool (*got_t)(void *u, const uint8_t *b, size_t n);          // false: that's enough
static int unzip(zip_t *z, const uint8_t *p, size_t n, bool more, bool zlib, got_t got, void *u)       // 1: go on, 0: finished, -1: broken
{
    for (;;) {
        size_t in = n, out = TINFL_LZ_DICT_SIZE - z->at; tinfl_status s = tinfl_decompress(&z->d, p, &in, z->win, z->win + z->at, &out, (more ? TINFL_FLAG_HAS_MORE_INPUT : 0) | (zlib ? TINFL_FLAG_PARSE_ZLIB_HEADER : 0));
        p += in; n -= in; if (out && !got(u, z->win + z->at, out)) return 0;
        z->at = (z->at + out) & (TINFL_LZ_DICT_SIZE - 1); if (s < 0) return -1;
        if (s == TINFL_STATUS_DONE) return 0;
        if (s == TINFL_STATUS_NEEDS_MORE_INPUT) return more ? 1 : -1;
    }
}

/* ---- PNG, row by row ---- */
typedef struct { sink_t s; int w, h, ch, depth, type, bpp, left; size_t line, at; uint8_t *a, *b, *px, pal[256][4]; int key[3]; bool has_key; } png_t;
static void png_line(png_t *g)
{
    uint8_t *c = g->a + 1, *u = g->b + 1; size_t n = g->line; int b = g->bpp;
    switch (g->a[0]) {
        case 1: for (size_t i = b; i < n; i++) c[i] += c[i - b]; break;
        case 2: for (size_t i = 0; i < n; i++) c[i] += u[i]; break;
        case 3: for (size_t i = 0; i < n; i++) c[i] += ((i < (size_t)b ? 0 : c[i - b]) + u[i]) >> 1; break;
        case 4: for (size_t i = 0; i < n; i++) { int l = i < (size_t)b ? 0 : c[i - b], up = u[i], ul = i < (size_t)b ? 0 : u[i - b], p = l + up - ul, x = abs(p - l), y = abs(p - up), z = abs(p - ul); c[i] += x <= y && x <= z ? l : y <= z ? up : ul; }
    }
    uint8_t *o = g->px; int d = g->depth, st = d == 16 ? 2 : 1;
    for (int x = 0; x < g->w; x++, o += 4) {
        if (d < 8) { int v = c[x * d >> 3] >> (8 - d - (x * d & 7)) & ((1 << d) - 1); if (g->type == 3) memcpy(o, g->pal[v], 4); else { o[0] = o[1] = o[2] = v * 255 / ((1 << d) - 1); o[3] = g->has_key && v == g->key[0] ? 0 : 255; } continue; }
        const uint8_t *q = c + (size_t)x * g->ch * st;
        #define V16(i) (d == 16 ? q[(i) * 2] << 8 | q[(i) * 2 + 1] : q[i])
        if (g->type == 3) memcpy(o, g->pal[q[0]], 4);
        else if (g->ch < 3) { o[0] = o[1] = o[2] = q[0]; o[3] = g->ch == 2 ? q[st] : g->has_key && V16(0) == g->key[0] ? 0 : 255; }
        else { o[0] = q[0]; o[1] = q[st]; o[2] = q[2 * st]; o[3] = g->ch == 4 ? q[3 * st] : g->has_key && V16(0) == g->key[0] && V16(1) == g->key[1] && V16(2) == g->key[2] ? 0 : 255; }
    }
    sink_row(&g->s, g->px); uint8_t *t = g->a; g->a = g->b; g->b = t;
}
static bool png_got(void *u, const uint8_t *b, size_t n)
{
    png_t *g = u;
    while (n && g->left) { size_t k = g->line + 1 - g->at; if (k > n) k = n; memcpy(g->a + g->at, b, k); g->at += k; b += k; n -= k; if (g->at == g->line + 1) { g->at = 0; png_line(g); g->left--; } }
    return g->left > 0;
}
static uint8_t *open_png(const uint8_t *f, size_t n, int sw, int sh, int *w, int *h, int *rw, int *rh)
{
    if (n < 45 || memcmp(f + 12, "IHDR", 4)) return NULL;
    static const uint8_t CH[7] = { 1, 0, 3, 1, 2, 0, 4 }; png_t *g = BIG_ALLOC(sizeof *g); zip_t *z = NULL; uint8_t *r = NULL; if (!g) return NULL;
    g->w = BE32(f + 16); g->h = BE32(f + 20); g->depth = f[24]; g->type = f[25]; int d = g->depth;
    if (g->type > 6 || !(g->ch = CH[g->type]) || !(d == 8 || d == 16 || ((d == 1 || d == 2 || d == 4) && g->ch == 1)) || f[28] || !sink_open(&g->s, g->w, g->h, sw, sh)) { BIG_FREE(g); return NULL; }        // f[28]: rows in another order, the other decoder does those
    g->line = ((size_t)g->w * g->ch * d + 7) / 8; g->bpp = g->ch * d / 8; if (!g->bpp) g->bpp = 1;
    g->left = g->h; g->a = BIG_ALLOC(g->line + 1); g->b = BIG_ALLOC(g->line + 1); g->px = BIG_ALLOC(g->w * 4); z = BIG_ALLOC(sizeof *z); for (int i = 0; i < 256; i++) g->pal[i][3] = 255;
    int st = g->a && g->b && g->px && z ? 1 : -1; if (z) tinfl_init(&z->d);
    for (size_t p = 33; st == 1 && g->left && p + 12 <= n;) {
        size_t l = BE32(f + p); const uint8_t *q = f + p + 8; if (l > n - p - 12) l = n - p - 12;          // cut off: show what is there
        if (!memcmp(f + p + 4, "PLTE", 4)) for (size_t i = 0; i < l / 3 && i < 256; i++) memcpy(g->pal[i], q + i * 3, 3);
        else if (!memcmp(f + p + 4, "tRNS", 4)) { if (g->type == 3) for (size_t i = 0; i < l && i < 256; i++) g->pal[i][3] = q[i]; else if (l >= (g->ch == 3 ? 6u : 2u)) { g->has_key = true; for (int i = 0; i < (g->ch == 3 ? 3 : 1); i++) g->key[i] = q[i * 2] << 8 | q[i * 2 + 1]; } }
        else if (!memcmp(f + p + 4, "IDAT", 4)) st = unzip(z, q, l, true, true, png_got, g);
        else if (!memcmp(f + p + 4, "IEND", 4)) break;
        p += l + 12;
    }
    bool ok = g->left < g->h && st >= 0;
    r = sink_done(&g->s, ok, w, h, rw, rh);
    if (g->a) BIG_FREE(g->a);
    if (g->b) BIG_FREE(g->b);
    if (g->px) BIG_FREE(g->px);
    if (z) BIG_FREE(z);
    BIG_FREE(g); return r;
}

/* ---- WebP ---- */
static uint8_t *open_webp(const uint8_t *f, size_t n, int sw, int sh, int *w, int *h, int *rw, int *rh)
{
    WebPDecoderConfig c; if (!WebPInitDecoderConfig(&c) || WebPGetFeatures(f, n, &c.input) != VP8_STATUS_OK) return NULL;
    uint8_t *one = NULL;
    if (c.input.has_animation) {                           // moving: the first picture, wrapped as a file of its own
        for (size_t p = 12; p + 32 < n;) {
            size_t l = LE32(f + p + 4); if (l > n - p - 8) break;
            if (!memcmp(f + p, "ANMF", 4) && l > 24) {
                const uint8_t *q = f + p + 8; size_t m = l - 16; one = BIG_ALLOC(m + 30); if (!one) return NULL;
                memcpy(one, "RIFF\0\0\0\0WEBPVP8X\x0a\0\0\0\x10\0\0\0", 24); uint32_t t = m + 22; for (int i = 0; i < 4; i++) one[4 + i] = t >> 8 * i;
                memcpy(one + 24, q + 6, 6); memcpy(one + 30, q + 16, m); f = one; n = m + 30; break;
            }
            p += 8 + l + (l & 1);
        }
        if (!one || !WebPInitDecoderConfig(&c) || WebPGetFeatures(f, n, &c.input) != VP8_STATUS_OK) { if (one) BIG_FREE(one); return NULL; }
    }
    int W = c.input.width, H = c.input.height, ow = W, oh = H; if (W > sw && H > sh) { ow = sw; oh = (int64_t)H * sw / W; if (oh < sh) { oh = sh; ow = (int64_t)W * sh / H; } } else if (W > 4 * sw || H > 4 * sh) { int k = W / sw > H / sh ? W / sw : H / sh; ow = W / k; oh = H / k; if (ow < 1) ow = 1; if (oh < 1) oh = 1; }
    uint8_t *o = pics_room((size_t)ow * oh * 4) ? BIG_ALLOC((size_t)ow * oh * 4) : NULL;
    if (o) {
        if (ow != W) { c.options.use_scaling = 1; c.options.scaled_width = ow; c.options.scaled_height = oh; }
        c.output.colorspace = MODE_RGBA; c.output.is_external_memory = 1; c.output.u.RGBA.rgba = o; c.output.u.RGBA.stride = ow * 4; c.output.u.RGBA.size = (size_t)ow * oh * 4;
        if (WebPDecode(f, n, &c) != VP8_STATUS_OK) { BIG_FREE(o); o = NULL; } else { *w = ow; *h = oh; *rw = W; *rh = H; }
        WebPFreeDecBuffer(&c.output);
    }
    if (one) BIG_FREE(one);
    return o;
}

/* ---- TIFF: scans and photos in strips, plain or packed ---- */
typedef struct { uint8_t *o; size_t n, at; } cup_t;
static bool cup_got(void *u, const uint8_t *b, size_t n) { cup_t *c = u; if (n > c->n - c->at) n = c->n - c->at; memcpy(c->o + c->at, b, n); c->at += n; return c->at < c->n; }
static size_t lzw(const uint8_t *p, size_t n, uint8_t *o, size_t m)
{
    typedef struct { uint16_t up; uint8_t c, first; uint16_t len; } e_t; e_t *t = malloc(4097 * sizeof *t); if (!t) return 0;
    for (int i = 0; i < 256; i++) t[i] = (e_t){ 0, i, i, 1 };
    int next = 258, bits = 9, old = -1; uint32_t acc = 0; int have = 0; size_t at = 0;
    for (;;) {
        while (have < bits) { if (!n) goto end; acc = acc << 8 | *p++; have += 8; n--; }
        int c = acc >> (have - bits) & ((1 << bits) - 1); have -= bits;
        if (c == 257) break;
        if (c == 256) { next = 258; bits = 9; old = -1; continue; }
        if (c > next || (old < 0 && c > 255) || (c == next && old < 0)) break;
        int e = c < next ? c : old, l = t[e].len + (c == next); if (at + l > m) { l = m - at; if (l <= 0) break; }
        size_t q = at + t[e].len; if (c == next && q < m) o[q] = t[old].first;
        for (int k = e; q > at; k = t[k].up) { q--; if (q < m) o[q] = t[k].c; }
        if (old >= 0 && next < 4096) { t[next] = (e_t){ old, t[e].first, t[old].first, t[old].len + 1 }; if (c == next) t[next].c = t[old].first; next++; }
        at += l; old = c; if (at >= m) break;
        if (next + 1 >= 1 << bits && bits < 12) bits++;
    }
end:
    free(t); return at;
}
static uint8_t *open_tiff(const uint8_t *f, size_t n, int sw, int sh, int *rw_, int *rh_, int *rw, int *rh)
{
    bool le = f[0] == 'I';
    #define T16(p) (le ? LE16(p) : (p)[0] << 8 | (p)[1])
    #define T32(p) (le ? LE32(p) : BE32(p))
    size_t d = T32(f + 4); if (d + 2 > n) return NULL;
    int W = 0, H = 0, bits = 1, comp = 1, ph = 1, spp = 1, planar = 1, pred = 1; uint32_t rps = 0xFFFFFFFF; const uint8_t *off = NULL, *cnt = NULL, *cm = NULL; int ot = 4, ct = 4, on = 0;
    for (int i = 0, c = T16(f + d); i < c && d + 2 + i * 12 + 12 <= n; i++) {
        const uint8_t *e = f + d + 2 + i * 12; int tag = T16(e), ty = T16(e + 2); uint32_t k = T32(e + 4); int sz = ty == 3 ? 2 : ty == 4 ? 4 : ty == 1 ? 1 : 8; const uint8_t *q = e + 8;
        if (k > n || (uint64_t)k * sz > 4) { uint32_t o = T32(e + 8); if (k > n || (uint64_t)o + (uint64_t)k * sz > n) { if (tag == 273 || tag == 258) return NULL; continue; } q = f + o; }
        uint32_t v = sz == 2 ? (uint32_t)T16(q) : sz == 4 ? T32(q) : *q;
        switch (tag) { case 256: W = v; break; case 257: H = v; break; case 258: bits = v; break; case 259: comp = v; break; case 262: ph = v; break; case 273: off = q; ot = sz; on = k; break; case 277: spp = v; break; case 278: rps = v; break;
            case 279: cnt = q; ct = sz; if ((int)k < on) return NULL; break; case 284: planar = v; break; case 317: pred = v; break; case 320: if (k >= 3u << bits && bits <= 8) cm = q; break; case 322: return NULL; }
    }
    if (!off || !cnt || W < 1 || H < 1 || W > SIDE_MAX || H > SIDE_MAX || spp < 1 || spp > 8 || (planar != 1 && spp > 1) || !(bits == 8 || bits == 16 || (spp == 1 && (bits == 1 || bits == 4))) || ph > 3 || (ph == 2 && spp < 3) || (ph == 3 && !cm) || !rps) return NULL;
    size_t line = ((size_t)W * spp * bits + 7) / 8; if (rps > (uint32_t)H) rps = H;
    sink_t s; if (!sink_open(&s, W, H, sw, sh)) return NULL;
    size_t m = line * rps; uint8_t *b = pics_room(m) ? BIG_ALLOC(m) : NULL, *px = BIG_ALLOC(W * 4); zip_t *z = comp == 8 || comp == 32946 ? BIG_ALLOC(sizeof *z) : NULL; bool ok = b && px && (z || (comp != 8 && comp != 32946));
    for (int i = 0; ok && i < on && s.y < H; i++) {
        uint32_t o = ot == 2 ? (uint32_t)T16(off + i * 2) : T32(off + i * 4), l = ct == 2 ? (uint32_t)T16(cnt + i * 2) : T32(cnt + i * 4); if (o >= n) break; if (l > n - o) l = n - o;
        const uint8_t *p = f + o; memset(b, 0, m); size_t need = line * (rps < (uint32_t)(H - s.y) ? rps : (uint32_t)(H - s.y));
        if (comp == 1) memcpy(b, p, l < need ? l : need);
        else if (comp == 5) lzw(p, l, b, need);
        else if (z) { tinfl_init(&z->d); z->at = 0; cup_t c = { b, need, 0 }; unzip(z, p, l, false, true, cup_got, &c); }
        else if (comp == 32773) { size_t a = 0; const uint8_t *e = p + l; while (p < e && a < need) { int c = (int8_t)*p++; if (c >= 0) { size_t k = c + 1; if (k > (size_t)(e - p)) k = e - p; if (k > need - a) k = need - a; memcpy(b + a, p, k); a += k; p += k; } else if (c != -128 && p < e) { size_t k = 1 - c; if (k > need - a) k = need - a; memset(b + a, *p++, k); a += k; } } }
        else { ok = false; break; }
        for (size_t y = 0; y < need / line; y++) {
            uint8_t *q = b + y * line, *u = px;
            if (pred == 2 && bits == 8) for (size_t x = spp; x < line; x++) q[x] += q[x - spp];
            if (pred == 2 && bits == 16) for (size_t x = spp; x < line / 2; x++) { int v = T16(q + x * 2) + T16(q + (x - spp) * 2); q[x * 2 + !le] = v; q[x * 2 + le] = v >> 8; }
            int hi = bits == 16 && le;
            for (int x = 0; x < W; x++, u += 4) {
                u[3] = 255;
                if (bits < 8) { int v = q[x * bits >> 3] >> (8 - bits - (x * bits & 7)) & ((1 << bits) - 1); if (ph == 3) for (int k = 0; k < 3; k++) u[k] = T16(cm + ((k << bits) + v) * 2) >> 8; else { v = v * 255 / ((1 << bits) - 1); u[0] = u[1] = u[2] = ph ? v : 255 - v; } continue; }
                const uint8_t *c = q + (size_t)x * spp * bits / 8; int st = bits / 8;
                if (ph == 3) for (int k = 0; k < 3; k++) u[k] = T16(cm + ((k << 8) + c[hi]) * 2) >> 8;
                else if (ph == 2) { for (int k = 0; k < 3; k++) u[k] = c[k * st + hi]; if (spp == 4) u[3] = c[3 * st + hi]; }
                else u[0] = u[1] = u[2] = ph ? c[hi] : 255 - c[hi];
            }
            sink_row(&s, px);
        }
    }
    ok = ok && s.y > 0; if (b) BIG_FREE(b);
    if (px) BIG_FREE(px);
    if (z) BIG_FREE(z);
    return sink_done(&s, ok, rw_, rh_, rw, rh);
}

/* ---- QOI ---- */
static uint8_t *open_qoi(const uint8_t *f, size_t n, int sw, int sh, int *w, int *h, int *rw, int *rh)
{
    sink_t s; int W = BE32(f + 4), H = BE32(f + 8); if (!sink_open(&s, W, H, sw, sh)) return NULL;
    uint8_t t[64][4] = { 0 }, c[4] = { 0, 0, 0, 255 }, *px = BIG_ALLOC(W * 4); size_t p = 14; int run = 0;
    for (int y = 0; px && y < H; y++) {
        for (int x = 0; x < W; x++) {
            if (run) run--;
            else if (p < n) {
                int b = f[p++];
                if (b == 254 && p + 3 <= n) { memcpy(c, f + p, 3); p += 3; } else if (b == 255 && p + 4 <= n) { memcpy(c, f + p, 4); p += 4; }
                else if (b >> 6 == 0) memcpy(c, t[b], 4);
                else if (b >> 6 == 1) { c[0] += (b >> 4 & 3) - 2; c[1] += (b >> 2 & 3) - 2; c[2] += (b & 3) - 2; }
                else if (b >> 6 == 2 && p < n) { int g = (b & 63) - 32, k = f[p++]; c[0] += g - 8 + (k >> 4); c[1] += g; c[2] += g - 8 + (k & 15); }
                else if (b >> 6 == 3) run = b & 63;
                memcpy(t[(c[0] * 3 + c[1] * 5 + c[2] * 7 + c[3] * 11) & 63], c, 4);
            }
            memcpy(px + x * 4, c, 4);
        }
        sink_row(&s, px);
    }
    bool ok = px; if (px) BIG_FREE(px);
    return sink_done(&s, ok, w, h, rw, rh);
}

/* ---- icons: the largest one inside ---- */
static uint8_t *open_ico(const uint8_t *f, size_t n, int sw, int sh, int *w, int *h, int *rw, int *rh)
{
    int c = LE16(f + 4), best = -1, size = 0; for (int i = 0; i < c && 22u + i * 16 <= n; i++) { const uint8_t *e = f + 6 + i * 16; int s = (e[0] ? e[0] : 256) * 64 + LE16(e + 6); if (s > size) { size = s; best = i; } }
    if (best < 0) return NULL;
    size_t o = LE32(f + 6 + best * 16 + 12), l = LE32(f + 6 + best * 16 + 8); if (o >= n || l > n - o || l < 45) return NULL;
    const uint8_t *p = f + o; if (p[0] == 0x89) return open_png(p, l, sw, sh, w, h, rw, rh);
    uint32_t hs = LE32(p); int W = LE32(p + 4), H = (int)LE32(p + 8) / 2, b = LE16(p + 14), col = LE32(p + 32); if (hs < 40 || W < 1 || H < 1 || W > 1024 || H > 1024 || !(b == 1 || b == 4 || b == 8 || b == 24 || b == 32)) return NULL;
    if (b <= 8 && (!col || col > 1 << b)) col = 1 << b; 
    if (b > 8) col = 0;
    size_t line = (W * b + 31) / 32 * 4, ml = (W + 31) / 32 * 4; const uint8_t *pal = p + hs, *d = pal + col * 4, *m = d + line * H; if ((size_t)(m - p) > l) return NULL;
    bool mask = (size_t)(m - p) + ml * H <= l, seen = false; uint8_t *r = BIG_ALLOC(W * H * 4); if (!r) return NULL;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        const uint8_t *q = d + (H - 1 - y) * line; uint8_t *u = r + (y * W + x) * 4;
        if (b >= 24) { q += x * b / 8; u[0] = q[2]; u[1] = q[1]; u[2] = q[0]; u[3] = b == 32 ? q[3] : 255; if (b == 32 && q[3]) seen = true; }
        else { int v = q[x * b >> 3] >> (8 - b - (x * b & 7)) & ((1 << b) - 1); if (v >= col) v = 0; u[0] = pal[v * 4 + 2]; u[1] = pal[v * 4 + 1]; u[2] = pal[v * 4]; u[3] = 255; }
    }
    if (!seen) for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) r[(y * W + x) * 4 + 3] = mask && m[(H - 1 - y) * ml + (x >> 3)] >> (7 - (x & 7)) & 1 ? 0 : 255;
    *w = *rw = W; *h = *rh = H; return r;
}

/* ---- drawings: made exactly for this screen ---- */
static uint8_t *open_svg(uint8_t *f, size_t n, int sw, int sh, int *w, int *h, int *rw, int *rh)
{
    NSVGimage *g = nsvgParse((char *)f, "px", 96); if (!g) return NULL;
    uint8_t *o = NULL; float W = g->width, H = g->height;
    if (!(W >= 1 && H >= 1)) { float b[4] = { 1e9f, 1e9f, -1e9f, -1e9f }; for (NSVGshape *s = g->shapes; s; s = s->next) { if (s->bounds[0] < b[0]) b[0] = s->bounds[0]; if (s->bounds[1] < b[1]) b[1] = s->bounds[1]; if (s->bounds[2] > b[2]) b[2] = s->bounds[2]; if (s->bounds[3] > b[3]) b[3] = s->bounds[3]; } W = b[2]; H = b[3]; }
    if (g->shapes && W > 0 && H > 0 && W < 1e6f && H < 1e6f) {
        float k = sw / W < sh / H ? sw / W : sh / H; int ow = W * k + .5f, oh = H * k + .5f; if (ow < 1) ow = 1; if (oh < 1) oh = 1;
        NSVGrasterizer *r = nsvgCreateRasterizer(); if (r && (o = BIG_ALLOC((size_t)ow * oh * 4))) { nsvgRasterize(r, g, 0, 0, k, o, ow, oh, ow * 4); *w = ow; *h = oh; *rw = W + .5f; *rh = H + .5f; }
        if (r) nsvgDeleteRasterizer(r);
    }
    nsvgDelete(g); return o;
}
static bool has(const uint8_t *f, size_t n, const char *s) { size_t l = strlen(s); if (n > 2000) n = 2000; for (size_t i = 0; i + l <= n; i++) if (!memcmp(f + i, s, l)) return true; return false; }

uint8_t *pics_open(uint8_t *f, size_t n, int sw, int sh, int *w, int *h, int *rw, int *rh)
{
    uint8_t *o = NULL; if (n < 24) return NULL;
    if (!memcmp(f, "\x89PNG", 4)) o = open_png(f, n, sw, sh, w, h, rw, rh);
    else if (!memcmp(f, "RIFF", 4) && !memcmp(f + 8, "WEBP", 4)) return open_webp(f, n, sw, sh, w, h, rw, rh);
    else if (!memcmp(f, "II*\0", 4) || !memcmp(f, "MM\0*", 4)) return open_tiff(f, n, sw, sh, w, h, rw, rh);
    else if (!memcmp(f, "qoif", 4)) return open_qoi(f, n, sw, sh, w, h, rw, rh);
    else if (!memcmp(f, "\0\0\1\0", 4) || !memcmp(f, "\0\0\2\0", 4)) { o = open_ico(f, n, sw, sh, w, h, rw, rh); if (o) return o; }
    else if (has(f, n, "<svg") || (f[0] == '<' && has(f, n, "http://www.w3.org/2000/svg"))) return open_svg(f, n, sw, sh, w, h, rw, rh);
    if (!o && (o = pics_stb(f, n, w, h))) { *rw = *w; *rh = *h; }
    return o;
}
void pics_flat(uint8_t *px, int c)
{
    uint64_t l = 0, a = 0; for (int i = 0; i < c; i++) { const uint8_t *p = px + i * 4; l += (uint32_t)(p[0] * 77 + p[1] * 150 + p[2] * 29) * p[3] >> 8; a += p[3]; }
    if (a >= (uint64_t)c * 255) return;
    int g = a && l / a > 150 ? 16 : 246;                    // light drawings on dark, dark ones on light
    for (int i = 0; i < c; i++) { uint8_t *p = px + i * 4; int v = p[3]; for (int k = 0; k < 3; k++) p[k] = (p[k] * v + g * (255 - v)) / 255; }
}
