// The drawing board for apps: smooth shapes, the letters of hands OS, and pictures. Everything in pixels of the 800x480 screen.
#include "../games/names.h"
#include "../ui/icons.h"
#include "../games/platform.h"
#include "apps.h"
#include "lvgl.h"
#include <math.h>
#include <string.h>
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
static void run(int y, int x0, int x1, uint16_t c, int a)          // x1 not included. All of it must be on the screen
{
    uint16_t *p = g_scr + y * W + x0, *e = g_scr + y * W + x1;
    if (a >= 252) {                                                // two at a time, in blocks of eight
        uint32_t d = c | (uint32_t)c << 16; if (p < e && (uintptr_t)p & 2) *p++ = c;
        for (; p + 8 <= e; p += 8) { uint32_t *q = (uint32_t *)(void *)p; q[0] = d; q[1] = d; q[2] = d; q[3] = d; }
        while (p < e) *p++ = c;
        return;
    }
    while (p < e) { *p = mix(*p, c, a); p++; }
}
static void span(int y, int x0, int x1, uint16_t c, int a)
{
    if (y < 0 || y >= H) return;
    if (x0 < 0) x0 = 0;
    if (x1 > W) x1 = W;
    if (x0 >= x1) return;
    if (a >= 252) COST(fill, x1 - x0); else COST(mix, x1 - x0);
    run(y, x0, x1, c, a);
}
static inline void dot(int x, int y, uint16_t c, float cover, int a) { COST(scan, 1); if ((unsigned)x >= W || (unsigned)y >= H || cover <= 0) return; uint16_t *p = g_scr + y * W + x; *p = mix(*p, c, cover >= 1 ? a : (int)(cover * a)); }
/* ---- The list. An app's drawing calls are only written down here. dr_flush() paints them, in rows of STRIP lines that the two cores take one after the other.
   Inside a strip the order is the order of the calls, so the picture is the same as if each call had painted at once. A strip also fits into the cache, with everything that lies on top of each other in it. ---- */
#define STRIP 24
#define STRIPS (H / STRIP)
#define CMDS 4096
enum { FILL, GRAD, RRECT, CIRCLE, RING, LINE, TRI, GLYPH, PICT, GRAB, PASTE };
typedef struct {
    uint8_t op, a; uint16_t k; int16_t y0, y1;                     // the lines it touches, y1 not included
    union {
        float f[9]; struct { int x0, x1; } r; struct { int x, y, w, h; uint32_t a, b; } g; struct { const uint8_t *b; int x, y, w; } t;
        struct { const uint32_t *px; int pw, sx, sw, x, y; bool own; } p; uint16_t *layer;
    };
    int16_t x0, x1;
} cmd_t;
IN_BIG static cmd_t list[CMDS]; static int ncmd;
#ifndef APP_COST
IN_BIG static uint16_t bin[STRIPS][CMDS]; static uint16_t nbin[STRIPS]; static int turn_;
uint32_t dr_wall, dr_busy, dr_calls;                                         // microseconds: how long painting took, and what both cores worked for it
static uint32_t busy[2];
#endif
static cmd_t *add(int op, int y0, int y1, uint16_t k, int a)       // NULL: nothing of it is on the screen
{
    if (y0 < 0) y0 = 0;
    if (y1 > H) y1 = H;
    if (y0 >= y1) return NULL;
    if (ncmd == CMDS) dr_flush();                                  // full: paint what there is and go on
#ifndef APP_COST
    for (int i = y0 / STRIP; i <= (y1 - 1) / STRIP; i++) bin[i][nbin[i]++] = ncmd;
#endif
    cmd_t *c = list + ncmd++; c->op = op; c->a = a; c->k = k; c->y0 = y0; c->y1 = y1; return c;
}
static inline void dab(int x, int y, uint16_t c, float cover, int a) { COST(scan, 1); uint16_t *p = g_scr + y * W + x; *p = mix(*p, c, cover >= 1 ? a : (int)(cover * a)); }        // a dot that is on the screen and not empty
static bool sane(float v) { return v > -20000 && v < 20000; }      // also false for "not a number"
void dr_cls(uint32_t c) { cmd_t *m = add(FILL, 0, H, to565(c), 255); if (m) { m->r.x0 = 0; m->r.x1 = W; } }
void dr_grad(int x, int y, int w, int h, uint32_t a, uint32_t b) { if (h <= 0 || w <= 0) return; cmd_t *m = add(GRAD, y, LV_MIN(y + h, H), 0, 255); if (m) { m->g.x = x; m->g.y = y; m->g.w = w; m->g.h = h; m->g.a = a; m->g.b = b; } }
static void p_grad(const cmd_t *m, int y0, int y1)
{
    const int x = m->g.x, y = m->g.y, w = m->g.w, h = m->g.h; const uint32_t a = m->g.a, b = m->g.b;
    static const int8_t D[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };       // hides the steps between two colors
    int x0 = LV_MAX(x, 0), x1 = LV_MIN(x + w, W);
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
    if (!(r > .5f)) { int x0 = lroundf(x), x1 = lroundf(x + w), y1 = LV_MIN((int)lroundf(y + h), H); cmd_t *m = add(FILL, lroundf(y), y1, k, a); if (m) { m->r.x0 = x0; m->r.x1 = x1; } return; }
    cmd_t *m = add(RRECT, floorf(y), ceilf(y + h), k, a); if (m) { m->f[0] = x; m->f[1] = y; m->f[2] = w; m->f[3] = h; m->f[4] = r; }
}
static void p_rrect(const cmd_t *m, int y0, int y1)
{
    const float x = m->f[0], y = m->f[1], w = m->f[2], h = m->f[3], r = m->f[4]; const uint16_t k = m->k; const int a = m->a;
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
    cmd_t *m = add(CIRCLE, floorf(y - r - 1), ceilf(y + r + 1), to565(c), a); if (m) { m->f[0] = x; m->f[1] = y; m->f[2] = r; }
}
static void p_circle(const cmd_t *m, int y0, int y1)
{
    const float x = m->f[0], y = m->f[1], r = m->f[2]; const uint16_t k = m->k; const int a = m->a;
    for (int j = y0; j < y1; j++) {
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
    cmd_t *m = add(RING, floorf(y - r - 1), ceilf(y + r + 1), to565(c), a); if (m) { m->f[0] = x; m->f[1] = y; m->f[2] = r; m->f[3] = LV_MAX(r - t, 0.f); }
}
static void p_ring(const cmd_t *m, int y0, int y1)
{
    const float x = m->f[0], y = m->f[1], r = m->f[2], n = m->f[3]; const uint16_t k = m->k; const int a = m->a;
    for (int j = y0; j < y1; j++) {
        float d = j + .5f - y, o = (r + .5f) * (r + .5f) - d * d, i = (n - .5f) * (n - .5f) - d * d; if (o <= 0) continue;
        o = sqrtf(o); i = n > .5f && i > 0 ? sqrtf(i) : -1; int x0 = LV_MAX((int)floorf(x - o), 0), x1 = LV_MIN((int)ceilf(x + o), W), h0 = i > 0 ? (int)ceilf(x - i) : x1, h1 = i > 0 ? (int)floorf(x + i) : x1;
        for (int q = x0; q < x1; q++) { if (q >= h0 && q < h1) { q = h1 - 1; continue; } float e = q + .5f - x, l = sqrtf(e * e + d * d); dot(q, j, k, LV_MIN(r + .5f - l, l - n + .5f), a); }
    }
}
void dr_line(float x0, float y0, float x1, float y1, float t, uint32_t c, int a)        // round ends
{
    if (!sane(x0) || !sane(y0) || !sane(x1) || !sane(y1) || !(t > 0) || t > 400 || a <= 0) return;
    float r = t / 2; cmd_t *m = add(LINE, floorf(LV_MIN(y0, y1) - r - 1), ceilf(LV_MAX(y0, y1) + r + 1), to565(c), a); if (m) { m->f[0] = x0; m->f[1] = y0; m->f[2] = x1; m->f[3] = y1; m->f[4] = r; }
}
static void p_line(const cmd_t *q, int j0, int j1)
{
    const float x0 = q->f[0], y0 = q->f[1], x1 = q->f[2], y1 = q->f[3], r = q->f[4]; const uint16_t k = q->k; const int a = q->a;
    const float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, out = (r + .5f) * (r + .5f), full = r > .52f ? (r - .51f) * (r - .51f) : -1;        // closer than full is solid for certain
    float lx = LV_MIN(x0, x1) - r - 1, hx = LV_MAX(x0, x1) + r + 1, lean = 0, half = 1e9f; if (fabsf(dy) > .01f) { lean = dx / dy; half = (r + .5f) * sqrtf(l2) / fabsf(dy) + 1.5f; }        // in each row only near the line
#ifdef APP_COST
    const float len = sqrtf(l2);
#endif
    for (int j = j0; j < j1; j++) {
        const float py = j + .5f - y0, pd = py * dy;
#ifdef APP_COST                                    // counted as if the whole neighbourhood were looked at, so the numbers stay comparable
        { float a0 = lx, a1 = hx; if (fabsf(dy) > .01f) { float m = x0 + py * dx / dy, w = (r + 1) * len / fabsf(dy) + 1; a0 = LV_MAX(a0, m - w); a1 = LV_MIN(a1, m + w); } COST(scan, LV_MAX(0, LV_MIN((int)a1 + 1, W) - LV_MAX((int)a0, 0))); }
#endif
        const float m = x0 + py * lean; int i = LV_MAX((int)LV_MAX(lx, m - half), 0), e = LV_MIN((int)LV_MIN(hx, m + half) + 1, W);
        /* The distance to a line has one valley per row. So from the left and from the right only as far as the line is solid, a little more than exactly, and everything between is solid too. */
#define COVER(i, todo) { float px = i + .5f - x0, u = l2 > 0 ? (px * dx + pd) / l2 : 0; u = u < 0 ? 0 : u > 1 ? 1 : u; float qx = px - u * dx, qy = py - u * dy, d = qx * qx + qy * qy; if (d < full) todo; if (d < out) { float cv = r + .5f - sqrtf(d); if (cv > 0) dab(i, j, k, cv, a); else COST(scan, 1); } }
        for (; i < e; i++) COVER(i, break)
        for (; i < e; e--) COVER(e - 1, break)
        if (i < e) { COST(scan, e - i); run(j, i, e, k, a); }
    }
}
void dr_tri(const float *p, uint32_t c, int a)
{
    for (int i = 0; i < 6; i++) if (!sane(p[i])) return;
    float n[3][3], s = (p[2] - p[0]) * (p[5] - p[1]) - (p[3] - p[1]) * (p[4] - p[0]); if (fabsf(s) < .01f || a <= 0) return;
    for (int i = 0; i < 3; i++) { int q = (i + 1) % 3; float ex = p[q * 2] - p[i * 2], ey = p[q * 2 + 1] - p[i * 2 + 1], l = sqrtf(ex * ex + ey * ey) * (s > 0 ? 1 : -1); n[i][0] = -ey / l; n[i][1] = ex / l; n[i][2] = -(n[i][0] * p[i * 2] + n[i][1] * p[i * 2 + 1]) + .5f; }
    int x0 = LV_MAX((int)LV_MIN3(p[0], p[2], p[4]) - 1, 0), x1 = LV_MIN((int)LV_MAX3(p[0], p[2], p[4]) + 2, W); if (x0 >= x1) return;
    cmd_t *m = add(TRI, (int)LV_MIN3(p[1], p[3], p[5]) - 1, (int)LV_MAX3(p[1], p[3], p[5]) + 2, to565(c), a); if (m) { memcpy(m->f, n, sizeof n); m->x0 = x0; m->x1 = x1; }
}
static void p_tri(const cmd_t *m, int y0, int y1)
{
    float n[3][3]; memcpy(n, m->f, sizeof n); const int x0 = m->x0, x1 = m->x1, a = m->a; const uint16_t k = m->k;
    float g[3], ig[3]; for (int q = 0; q < 3; q++) { g[q] = n[q][0]; ig[q] = fabsf(g[q]) > 1e-6f ? 1 / g[q] : 0; }
    for (int j = y0; j < y1; j++) {
        COST(scan, x1 - x0); float lo = x0, hi = x1, in0 = x0, in1 = x1;        // lo..hi: where there can be anything. in0..in1: solid for certain
        for (int q = 0; q < 3; q++) {
            const float c = n[q][1] * (j + .5f) + n[q][2] + g[q] * .5f, v0 = (-.02f - c) * ig[q], v1 = (1.02f - c) * ig[q];
            if (ig[q] > 0) { lo = LV_MAX(lo, v0 - 1); in0 = LV_MAX(in0, v1 + 1); } else if (ig[q] < 0) { hi = LV_MIN(hi, v0 + 2); in1 = LV_MIN(in1, v1 - 1); } else { if (c < -.02f) hi = lo; if (c < 1.02f) in1 = in0; }
        }
        if (!(lo < hi)) continue;
        int a0 = lo, a1 = LV_MIN((int)hi + 1, x1), b0 = a1, b1 = a1; if (in0 < in1) { b0 = LV_MIN((int)in0 + 1, a1); b1 = LV_MAX((int)in1, b0); if (b1 > a1) b1 = a1; }
#define EDGE(i) { float d = 1; for (int q = 0; q < 3; q++) d = LV_MIN(d, n[q][0] * (i + .5f) + n[q][1] * (j + .5f) + n[q][2]); if (d > 0) dab(i, j, k, d, a); }
        for (int i = a0; i < b0; i++) EDGE(i)
        if (b0 < b1) { COST(scan, b1 - b0); run(j, b0, b1, k, a); }
        for (int i = b1; i < a1; i++) EDGE(i)
    }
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
static void p_glyph(const cmd_t *m, int y0, int y1)
{
    const uint8_t *b = m->t.b; const int x0 = m->t.x, w = m->t.w, a = m->a; const uint16_t k = m->k;
    for (int j = y0, i = (y0 - m->t.y) * w; j < y1; j++) for (int q = 0; q < w; q++, i++) { int o = i & 1 ? b[i >> 1] & 15 : b[i >> 1] >> 4; if (o && (unsigned)(x0 + q) < W) { uint16_t *p = g_scr + j * W + x0 + q; *p = mix(*p, k, o * 17 * a / 255); } }
}
static int put(const lv_font_t *f, const char *s, float x, float y, uint32_t c, int a, bool draw)
{
    uint16_t k = to565(c); int px = lroundf(x), py = lroundf(y), sx = px; uint32_t u = next(&s), v;
    for (; u; u = v) {
        v = next(&s); lv_font_glyph_dsc_t g; if (!lv_font_get_glyph_dsc(f, &g, u, v)) continue;
        if (draw && g.box_w) {
            const lv_font_fmt_txt_dsc_t *d = f->dsc; const uint8_t *b = d->glyph_bitmap + d->glyph_dsc[g.gid.index].bitmap_index; int x0 = px + g.ofs_x, y0 = py + f->line_height - f->base_line - g.box_h - g.ofs_y;
            COST(scan, g.box_w * g.box_h); cmd_t *m = x0 < W && x0 + g.box_w > 0 ? add(GLYPH, y0, y0 + g.box_h, k, a) : NULL; if (m) { m->t.b = b; m->t.x = x0; m->t.y = y0; m->t.w = g.box_w; }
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
    COST(mix, sw * p->h); if (x >= W || x + sw <= 0 || a <= 0) return;
    cmd_t *m = add(PICT, y, y + p->h, to565(tint), a); if (m) { m->p.px = p->px; m->p.pw = p->w; m->p.sx = sx; m->p.sw = sw; m->p.x = x; m->p.y = y; m->p.own = tint < 0; }
}
static void p_pict(const cmd_t *m, int y0, int y1)
{
    const int x = m->p.x, sw = m->p.sw, a = m->a; const bool own = m->p.own; const uint16_t t = m->k;
    for (int j = y0; j < y1; j++) { const uint32_t *s = m->p.px + (j - m->p.y) * m->p.pw + m->p.sx; uint16_t *d = g_scr + j * W + x; for (int i = LV_MAX(0, -x); i < sw && x + i < W; i++) { int o = (s[i] >> 24) * a / 255; if (o) d[i] = mix(d[i], own ? to565(s[i]) : t, o); } }
}
/* a copy of the picture as it is at this point of the list, and back */
void dr_keep(uint16_t *layer, bool back) { cmd_t *m = add(back ? PASTE : GRAB, 0, H, 0, 255); if (m) m->layer = layer; }
static void paint(const cmd_t *c, int b0, int b1)
{
    int y0 = LV_MAX(c->y0, b0), y1 = LV_MIN(c->y1, b1);
    switch (c->op) {
    case FILL: for (int j = y0; j < y1; j++) span(j, c->r.x0, c->r.x1, c->k, c->a); break;
    case GRAD: p_grad(c, y0, y1); break;
    case RRECT: p_rrect(c, y0, y1); break;
    case CIRCLE: p_circle(c, y0, y1); break;
    case RING: p_ring(c, y0, y1); break;
    case LINE: p_line(c, y0, y1); break;
    case TRI: p_tri(c, y0, y1); break;
    case GLYPH: p_glyph(c, y0, y1); break;
    case PICT: p_pict(c, y0, y1); break;
    case GRAB: memcpy(c->layer + y0 * W, g_scr + y0 * W, (y1 - y0) * W * 2); break;
    case PASTE: memcpy(g_scr + y0 * W, c->layer + y0 * W, (y1 - y0) * W * 2); break;
    }
}
#ifdef APP_COST                                    // handsDeveloper has one core, and counts every pixel once
void dr_flush(void) { for (int i = 0; i < ncmd; i++) paint(list + i, 0, H); ncmd = 0; }
#else
static void hand(int part)                         // one core: takes the next strip until none is left
{
    uint32_t t = plat_us();
    for (int s; (s = __atomic_fetch_add(&turn_, 1, __ATOMIC_RELAXED)) < STRIPS;) for (int i = 0; i < nbin[s]; i++) paint(list + bin[s][i], s * STRIP, (s + 1) * STRIP);
    busy[part] = plat_us() - t;
}
void dr_flush(void)
{
    if (!ncmd) return;
    uint32_t t = plat_us(); turn_ = 0; plat_dual(hand); dr_wall += plat_us() - t; dr_busy += busy[0] + busy[1]; dr_calls += ncmd;
    ncmd = 0; memset(nbin, 0, sizeof nbin);
}
#endif
void dr_back(bool pressed) { dr_circle(42, 42, 25, pressed ? 0x3D7BFF : 0x0B1020, pressed ? 255 : 150); put(&icon_24, IC_CARET_LEFT, 29, 42 - icon_24.line_height / 2, 0xFFFFFF, 255, true); }
