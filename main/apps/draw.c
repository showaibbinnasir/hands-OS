// The drawing board for apps: smooth shapes, the letters of hands OS, and pictures. Everything in pixels of the 800x480 screen.
#include "../games/names.h"
#include "../ui/icons.h"
#include "apps.h"
#include "lvgl.h"
#include <math.h>
#define W 800
#define H 480
extern uint16_t *g_scr;
LV_FONT_DECLARE(fs_12) LV_FONT_DECLARE(fs_15) LV_FONT_DECLARE(fs_17) LV_FONT_DECLARE(fs_20) LV_FONT_DECLARE(fs_22) LV_FONT_DECLARE(fs_25) LV_FONT_DECLARE(fs_28) LV_FONT_DECLARE(fs_33) LV_FONT_DECLARE(fs_40) LV_FONT_DECLARE(fs_48) LV_FONT_DECLARE(fs_60) LV_FONT_DECLARE(icon_24)
static inline uint16_t to565(uint32_t c) { return (c >> 8 & 0xF800) | (c >> 5 & 0x7E0) | (c >> 3 & 0x1F); }
static inline uint16_t mix(uint16_t b, uint16_t f, int a)          // a: 0..255
{
    uint32_t k = (a + 4) >> 3, x = (b | (uint32_t)b << 16) & 0x07E0F81F, y = (f | (uint32_t)f << 16) & 0x07E0F81F;
    x = (x + (((y - x) * k) >> 5)) & 0x07E0F81F; return x | x >> 16;
}
static void span(int y, int x0, int x1, uint16_t c, int a)         // x1 not included
{
    if (y < 0 || y >= H) return;
    if (x0 < 0) x0 = 0;
    if (x1 > W) x1 = W;
    uint16_t *p = g_scr + y * W + x0, *e = g_scr + y * W + x1;
    if (p >= e) return;
    if (a >= 252) {                                                // two at a time, in blocks of eight
        COST(fill, e - p); uint32_t d = c | (uint32_t)c << 16; if ((uintptr_t)p & 2) *p++ = c;
        for (; p + 8 <= e; p += 8) { uint32_t *q = (uint32_t *)(void *)p; q[0] = d; q[1] = d; q[2] = d; q[3] = d; }
        while (p < e) *p++ = c;
        return;
    }
    COST(mix, e - p); while (p < e) { *p = mix(*p, c, a); p++; }
}
static inline void dot(int x, int y, uint16_t c, float cover, int a) { COST(scan, 1); if ((unsigned)x >= W || (unsigned)y >= H || cover <= 0) return; uint16_t *p = g_scr + y * W + x; *p = mix(*p, c, cover >= 1 ? a : (int)(cover * a)); }
static bool sane(float v) { return v > -20000 && v < 20000; }      // also false for "not a number"
void dr_cls(uint32_t c) { uint16_t k = to565(c); for (int y = 0; y < H; y++) span(y, 0, W, k, 255); }
void dr_grad(int x, int y, int w, int h, uint32_t a, uint32_t b)
{
    if (h <= 0 || w <= 0) return;
    static const int8_t D[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };       // hides the steps between two colors
    int x0 = LV_MAX(x, 0), x1 = LV_MIN(x + w, W), y0 = LV_MAX(y, 0), y1 = LV_MIN(y + h, H);
    for (int j = y0; j < y1; j++) {
        int t = (j - y) * 256 / h, r = ((a >> 16 & 255) * (256 - t) + (b >> 16 & 255) * t) >> 4, g = ((a >> 8 & 255) * (256 - t) + (b >> 8 & 255) * t) >> 4, l = ((a & 255) * (256 - t) + (b & 255) * t) >> 4; uint16_t k[4];
        for (int i = 0; i < 4; i++) { int d = D[j & 3][i]; k[i] = LV_MIN((r + d * 8) >> 7, 31) << 11 | LV_MIN((g + d * 4) >> 6, 63) << 5 | LV_MIN((l + d * 8) >> 7, 31); }
        COST(fill, x1 - x0); uint16_t *p = g_scr + j * W; for (int i = x0; i < x1; i++) p[i] = k[i & 3];
    }
}
void dr_rect(float x, float y, float w, float h, float r, uint32_t c, int a)
{
    if (!sane(x) || !sane(y) || !sane(w) || !sane(h) || w <= 0 || h <= 0 || a <= 0) return;
    uint16_t k = to565(c); r = LV_MIN(r, LV_MIN(w, h) / 2);
    if (!(r > .5f)) { int x0 = lroundf(x), x1 = lroundf(x + w), y1 = LV_MIN((int)lroundf(y + h), H); for (int j = LV_MAX((int)lroundf(y), 0); j < y1; j++) span(j, x0, x1, k, a); return; }
    int y0 = LV_MAX((int)floorf(y), 0), y1 = LV_MIN((int)ceilf(y + h), H);
    for (int j = y0; j < y1; j++) {
        float cy = j + .5f - y, in = 0, up = LV_MIN(1.f, LV_MIN(cy, h - cy) + .5f); float d = cy < r ? r - cy : cy > h - r ? cy - (h - r) : 0;       // how far this row reaches into the round corners
        if (d > 0) { float q = r * r - d * d; in = q > 0 ? r - sqrtf(q) : r; }
        float l = x + in, e = x + w - in; int xi = (int)ceilf(l + 1), xe = (int)floorf(e - 1);
        if (d <= 0) { if (up < 1) { span(j, xi - 1, xe + 1, k, a * up); continue; } int i0 = ceilf(l), i1 = floorf(e); span(j, i0, i1, k, a); dot(i0 - 1, j, k, i0 - l, a); dot(i1, j, k, e - i1, a); continue; }
        for (int s = 0; s < 2; s++) { int from = s ? LV_MAX(xe, xi) : (int)floorf(x), to = s ? (int)ceilf(x + w) : LV_MIN(xi, LV_MAX(xe, xi)); float ccx = s ? x + w - r : x + r; for (int i = LV_MAX(from, 0); i < LV_MIN(to, W); i++) { float dx = s ? i + .5f - ccx : ccx - i - .5f; if (dx < 0) dx = 0; float cv = r - sqrtf(dx * dx + d * d) + .5f; if (cv > 0) dot(i, j, k, cv, a); } }
        if (xe > xi) { float cv = r - d + .5f; span(j, xi, xe, k, cv >= 1 ? a : (int)(a * LV_MAX(cv, 0.f))); }
    }
}
void dr_circle(float x, float y, float r, uint32_t c, int a)
{
    if (!sane(x) || !sane(y) || !(r > 0) || r > 2000 || a <= 0) return;
    uint16_t k = to565(c); int y1 = LV_MIN((int)ceilf(y + r + 1), H);
    for (int j = LV_MAX((int)floorf(y - r - 1), 0); j < y1; j++) {
        float d = j + .5f - y, o = (r + .5f) * (r + .5f) - d * d, i = (r - .5f) * (r - .5f) - d * d; if (o <= 0) continue;
        o = sqrtf(o); i = r > .5f && i > 0 ? sqrtf(i) : 0;
        int x0 = floorf(x - o), x1 = ceilf(x + o), a0 = i > 0 ? (int)ceilf(x - i) : x1, a1 = i > 0 ? (int)floorf(x + i) : x1; if (a1 < a0) a0 = a1 = x1;
        for (int q = LV_MAX(x0, 0); q < LV_MIN(a0, W); q++) { float e = q + .5f - x; dot(q, j, k, r + .5f - sqrtf(e * e + d * d), a); }
        span(j, a0, a1, k, a);
        for (int q = LV_MAX(a1, 0); q < LV_MIN(x1, W); q++) { float e = q + .5f - x; dot(q, j, k, r + .5f - sqrtf(e * e + d * d), a); }
    }
}
void dr_ring(float x, float y, float r, float t, uint32_t c, int a)        // r: the outer edge
{
    if (!sane(x) || !sane(y) || !(r > 0) || r > 2000 || !(t > 0) || a <= 0) return;
    uint16_t k = to565(c); float n = LV_MAX(r - t, 0.f); int y1 = LV_MIN((int)ceilf(y + r + 1), H);
    for (int j = LV_MAX((int)floorf(y - r - 1), 0); j < y1; j++) {
        float d = j + .5f - y, o = (r + .5f) * (r + .5f) - d * d, i = (n - .5f) * (n - .5f) - d * d; if (o <= 0) continue;
        o = sqrtf(o); i = n > .5f && i > 0 ? sqrtf(i) : -1; int x0 = LV_MAX((int)floorf(x - o), 0), x1 = LV_MIN((int)ceilf(x + o), W), h0 = i > 0 ? (int)ceilf(x - i) : x1, h1 = i > 0 ? (int)floorf(x + i) : x1;
        for (int q = x0; q < x1; q++) { if (q >= h0 && q < h1) { q = h1 - 1; continue; } float e = q + .5f - x, l = sqrtf(e * e + d * d); dot(q, j, k, LV_MIN(r + .5f - l, l - n + .5f), a); }
    }
}
void dr_line(float x0, float y0, float x1, float y1, float t, uint32_t c, int a)        // round ends
{
    if (!sane(x0) || !sane(y0) || !sane(x1) || !sane(y1) || !(t > 0) || t > 400 || a <= 0) return;
    uint16_t k = to565(c); float r = t / 2, dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, len = sqrtf(l2);
    int j0 = LV_MAX((int)floorf(LV_MIN(y0, y1) - r - 1), 0), j1 = LV_MIN((int)ceilf(LV_MAX(y0, y1) + r + 1), H); float lx = LV_MIN(x0, x1) - r - 1, hx = LV_MAX(x0, x1) + r + 1;
    for (int j = j0; j < j1; j++) {
        float a0 = lx, a1 = hx, py = j + .5f - y0;
        if (fabsf(dy) > .01f) { float m = x0 + py * dx / dy, w = (r + 1) * len / fabsf(dy) + 1; a0 = LV_MAX(a0, m - w); a1 = LV_MIN(a1, m + w); }       // only near the line
        COST(scan, LV_MAX(0, LV_MIN((int)a1 + 1, W) - LV_MAX((int)a0, 0)));
        for (int i = LV_MAX((int)a0, 0), e = LV_MIN((int)a1 + 1, W); i < e; i++) { float px = i + .5f - x0, u = l2 > 0 ? (px * dx + py * dy) / l2 : 0; u = u < 0 ? 0 : u > 1 ? 1 : u; float qx = px - u * dx, qy = py - u * dy, d = qx * qx + qy * qy; if (d < (r + .5f) * (r + .5f)) dot(i, j, k, r + .5f - sqrtf(d), a); }
    }
}
void dr_tri(const float *p, uint32_t c, int a)
{
    for (int i = 0; i < 6; i++) if (!sane(p[i])) return;
    float n[3][3], s = (p[2] - p[0]) * (p[5] - p[1]) - (p[3] - p[1]) * (p[4] - p[0]); if (fabsf(s) < .01f || a <= 0) return;
    for (int i = 0; i < 3; i++) { int q = (i + 1) % 3; float ex = p[q * 2] - p[i * 2], ey = p[q * 2 + 1] - p[i * 2 + 1], l = sqrtf(ex * ex + ey * ey) * (s > 0 ? 1 : -1); n[i][0] = -ey / l; n[i][1] = ex / l; n[i][2] = -(n[i][0] * p[i * 2] + n[i][1] * p[i * 2 + 1]) + .5f; }
    uint16_t k = to565(c); int x0 = LV_MAX((int)LV_MIN3(p[0], p[2], p[4]) - 1, 0), x1 = LV_MIN((int)LV_MAX3(p[0], p[2], p[4]) + 2, W), y0 = LV_MAX((int)LV_MIN3(p[1], p[3], p[5]) - 1, 0), y1 = LV_MIN((int)LV_MAX3(p[1], p[3], p[5]) + 2, H);
    for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) { COST(scan, 1); float d = 1; for (int q = 0; q < 3; q++) d = LV_MIN(d, n[q][0] * (i + .5f) + n[q][1] * (j + .5f) + n[q][2]); if (d > 0) dot(i, j, k, d, a); }
}
/* ---- letters: straight from the fonts built into hands OS ---- */
static const lv_font_t *face(int s)
{
    static const struct { int s; const lv_font_t *f; } F[] = { { 12, &fs_12 }, { 15, &fs_15 }, { 17, &fs_17 }, { 20, &fs_20 }, { 22, &fs_22 }, { 25, &fs_25 }, { 28, &fs_28 }, { 33, &fs_33 }, { 40, &fs_40 }, { 48, &fs_48 }, { 60, &fs_60 } };
    int b = 0; for (int i = 1; i < 11; i++) if (LV_ABS(F[i].s - s) < LV_ABS(F[b].s - s)) b = i;
    return F[b].f;
}
static uint32_t next(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s; uint32_t c = *p; if (!c) return 0;
    int n = c < 0x80 ? 0 : c >> 5 == 6 ? 1 : c >> 4 == 14 ? 2 : c >> 3 == 30 ? 3 : -1; if (n > 0) c &= 0x3F >> n; else if (n < 0) c = '?';
    p++; while (n-- > 0) { if ((*p & 0xC0) != 0x80) { c = '?'; break; } c = c << 6 | (*p++ & 0x3F); }
    *s = (const char *)p; return c;
}
static int put(const lv_font_t *f, const char *s, float x, float y, uint32_t c, int a, bool draw)
{
    uint16_t k = to565(c); int px = lroundf(x), py = lroundf(y), sx = px; uint32_t u = next(&s), v;
    for (; u; u = v) {
        v = next(&s); lv_font_glyph_dsc_t g; if (!lv_font_get_glyph_dsc(f, &g, u, v)) continue;
        if (draw && g.box_w) {
            const lv_font_fmt_txt_dsc_t *d = f->dsc; const uint8_t *b = d->glyph_bitmap + d->glyph_dsc[g.gid.index].bitmap_index; int x0 = px + g.ofs_x, y0 = py + f->line_height - f->base_line - g.box_h - g.ofs_y;
            COST(scan, g.box_w * g.box_h); for (int j = 0, i = 0; j < g.box_h; j++) for (int q = 0; q < g.box_w; q++, i++) { int o = i & 1 ? b[i >> 1] & 15 : b[i >> 1] >> 4; if (o && (unsigned)(x0 + q) < W && (unsigned)(y0 + j) < H) { uint16_t *p = g_scr + (y0 + j) * W + x0 + q; *p = mix(*p, k, o * 17 * a / 255); } }
        }
        px += g.adv_w;
    }
    return px - sx;
}
int dr_width(const char *s, int size) { return put(face(size), s, 0, 0, 0, 0, false); }
void dr_text(const char *s, float x, float y, int size, uint32_t c, int align, int a) { if (!sane(x) || !sane(y) || a <= 0) return; const lv_font_t *f = face(size); if (align) x -= put(f, s, 0, 0, 0, 0, false) / (align == 1 ? 2.f : 1.f); put(f, s, x, y, c, a, true); }
void dr_pict(const pict_t *p, int sx, int sw, int x, int y, int tint, int a)
{
    if (sx < 0 || sw <= 0 || sx + sw > p->w || x < -4000 || x > 4000 || y < -4000 || y > 4000) return;
    uint16_t t = to565(tint);
    COST(mix, sw * p->h); for (int j = LV_MAX(0, -y); j < p->h && y + j < H; j++) { const uint32_t *s = p->px + j * p->w + sx; uint16_t *d = g_scr + (y + j) * W + x; for (int i = LV_MAX(0, -x); i < sw && x + i < W; i++) { int o = (s[i] >> 24) * a / 255; if (o) d[i] = mix(d[i], tint < 0 ? to565(s[i]) : t, o); } }
}
void dr_back(bool pressed) { dr_circle(42, 42, 25, pressed ? 0x3D7BFF : 0x0B1020, pressed ? 255 : 150); put(&icon_24, IC_CARET_LEFT, 29, 42 - icon_24.line_height / 2, 0xFFFFFF, 255, true); }
