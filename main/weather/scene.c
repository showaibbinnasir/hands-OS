#include "scene.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../media/media.h"
#include "../fast/hxs_blend.h"
#define W 800
#define H 480
uint8_t *pic_gray(const uint8_t *f, int len, int *w, int *h); uint32_t *pic_argb(const uint8_t *f, int len, int *w, int *h); void pic_free(void *p);
#define ART(n) extern const uint8_t _binary_##n##_start[], _binary_##n##_end[]
ART(w_moon_jpg); ART(w_sun_jpg); ART(w_cloud_a_jpg); ART(w_cloud_b_jpg); ART(w_band_jpg); ART(w_icons_png);
#define GET(f, n, w, h) f(_binary_##n##_start, _binary_##n##_end - _binary_##n##_start, w, h)

typedef struct { uint16_t *t; int w, h; } tex_t;          // light in the high byte, cover 0..32 in the low one; one texel is 2x2 pixels
static tex_t ca, cb, band;
static uint8_t *moon, *sun; static int mw, mh;
uint32_t *wx_icons; int wx_icon_n;
typedef struct { uint16_t u, v; uint8_t lit, limb, cov; } sp_t;
static sp_t *sp;
static uint16_t *sky[2]; static int sk; static float skf = 1;           // two skies, cross-faded
static look_t L, T, N; static bool ready, any; static int paint_y = H + 1;     // N: the look whose sky is being painted, a few rows per picture
static int c0, c1 = H;                                                  // rows being drawn now: work goes in strips small enough for the fast cache
static float t_all, rot, vrot, held, flash; static bool holding;
static int wet_fill; static float moon_was = -1; static uint32_t rq_seen;
static float shine[3], shade[3];                                        // cloud colours, eased

static float rnd(void) { static uint32_t s = 0x1234567; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xFFFFFF) / 16777216.f; }
static float rr(float a, float b) { return a + (b - a) * rnd(); }
static inline uint16_t c16(int r, int g, int b) { return r >> 3 << 11 | g >> 2 << 5 | b >> 3; }
static inline uint32_t dbl(uint16_t c) { return c | (uint32_t)c << 16; }
static inline float cl(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

/* ------------------------------------------------------------------ setup -- */
static bool load(tex_t *o, const uint8_t *f, int len)
{
    int w = 0, h = 0; uint8_t *g = pic_gray(f, len, &w, &h);
    if (!g) return false;
    h /= 2; o->w = w; o->h = h; o->t = BIG_ALLOC(w * h * 2);
    if (o->t) for (int i = 0; i < w * h; i++) { int a = g[w * h + i]; a = a < 10 ? 0 : (a + 4) >> 3; o->t[i] = (g[i] >> 3) << 8 | (a > 32 ? 32 : a); }
    pic_free(g);
    return o->t != NULL;
}
static void light_moon(float phase)
{
    float th = 6.2831853f * phase, lx = sinf(th), lz = -cosf(th);
    for (int y = 0, i = 0; y < 2 * SPR; y++) for (int x = 0; x < 2 * SPR; x++, i++) {
        float X = (x + .5f - SPR) / SPR, Y = (y + .5f - SPR) / SPR, r2 = X * X + Y * Y;
        if (r2 >= 1.02f) continue;
        float z = r2 < 1 ? sqrtf(1 - r2) : 0, d = X * lx + z * lz;
        d = cl(d * 2.2f + .06f); d = d * d * (3 - 2 * d);
        sp[i].lit = (.035f + .965f * d * (.80f + .20f * z)) * 255;
    }
}
bool scene_init(void)
{
    if (ready) return true;
    int w, h;
    #define LOAD(t_, n) (t_.t || load(&t_, _binary_##n##_start, _binary_##n##_end - _binary_##n##_start))
    if (!LOAD(ca, w_cloud_a_jpg) || !LOAD(cb, w_cloud_b_jpg) || !LOAD(band, w_band_jpg)) return false;
    if (!moon) moon = GET(pic_gray, w_moon_jpg, &mw, &mh); if (!sun) sun = GET(pic_gray, w_sun_jpg, &w, &h);
    if (!wx_icons) { wx_icons = GET(pic_argb, w_icons_png, &w, &h); wx_icon_n = w / WXI; }
    if (!sp) sp = BIG_ALLOC(sizeof(sp_t) * 4 * SPR * SPR);
    for (int i = 0; i < 2; i++) if (!sky[i]) sky[i] = BIG_ALLOC(W * H * 2);
    if (!moon || !sun || !wx_icons || !sp || !sky[0] || !sky[1]) return false;
    for (int y = 0, i = 0; y < 2 * SPR; y++) for (int x = 0; x < 2 * SPR; x++, i++) {
        float X = (x + .5f - SPR) / SPR, Y = (y + .5f - SPR) / SPR, r = sqrtf(X * X + Y * Y), e = (1 - r) * SPR + .5f;
        if (e <= 0) continue;
        float z = r < 1 ? sqrtf(1 - r * r) : 0, la = asinf(LV_CLAMP(-1.f, Y, 1.f)), lo = atan2f(X, z);
        sp[i] = (sp_t){ .u = (uint16_t)((lo / 6.2831853f + .5f) * mw) % mw, .v = LV_MIN(mh - 1, (int)((la / 3.14159265f + .5f) * mh)), .limb = (.42f + .58f * powf(z, .55f)) * 255, .cov = cl(e) * 32 };
    }
    ready = true;
    return true;
}
void scene_free(void) { ready = any = false; for (int i = 0; i < 2; i++) { BIG_FREE(sky[i]); sky[i] = NULL; } BIG_FREE(sp); sp = NULL; moon_was = -1; paint_y = H + 1; rq_seen = 0; }
/* -------------------------------------------------------------------- sky -- */
typedef struct { uint32_t a, b, c, hi, lo; } pal_t;                      // top, middle, bottom, cloud light, cloud shadow
static const pal_t DAY[6] = {
    { 0x1650B2, 0x3A84DC, 0x8CC1F1, 0xFFFFFF, 0x6D86A8 }, { 0x2C5E9E, 0x5588BE, 0x95B7D6, 0xF7FAFF, 0x5F738F }, { 0x2B3A48, 0x485B6A, 0x687986, 0xC3CED9, 0x3A4654 },
    { 0x141A25, 0x283141, 0x424E5F, 0x929FB3, 0x1B212D }, { 0x52657E, 0x788BA4, 0xA3B3C5, 0xF2F6FB, 0x71829A }, { 0x5F6A76, 0x7D8893, 0x98A2AB, 0xD2D8DE, 0x848F9A } };
static const pal_t NIGHT[6] = {
    { 0x03060F, 0x0A1430, 0x233466, 0xB9C6E6, 0x1C2744 }, { 0x060A15, 0x101A33, 0x263458, 0xA3B1D2, 0x161F36 }, { 0x05080E, 0x0E151F, 0x1C2733, 0x6D7B8F, 0x10161F },
    { 0x04060B, 0x0C111B, 0x1A212E, 0x5B677C, 0x0B0F17 }, { 0x0D1422, 0x1E293D, 0x3A475F, 0xAEBBD2, 0x28334A }, { 0x10151C, 0x1F262F, 0x333B45, 0x7F8995, 0x2A323C } };
static void un(uint32_t c, float *o) { o[0] = c >> 16; o[1] = c >> 8 & 255; o[2] = c & 255; }
static void paint(uint16_t *o, const look_t *l, int y0, int y1)
{
    static const uint8_t B4[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };
    const pal_t *p = (l->night ? NIGHT : DAY) + l->sky;
    float a[3], b[3], c[3], q[3], g[3]; un(p->a, a); un(p->b, b); un(p->c, c);
    if (l->low_sun > 0 && l->sky <= SK_CLOUDS) {
        static const uint32_t D[3] = { 0x232C66, 0xA54F78, 0xF39A5C }; float *t[3] = { a, b, c };
        for (int i = 0; i < 3; i++) { un(D[i], q); for (int k = 0; k < 3; k++) t[i][k] += (q[k] - t[i][k]) * l->low_sun * .85f; }
    }
    float open = 1 - cl((l->clouds - .35f) * 1.5f) * .85f; if (l->sky >= SK_RAIN) open = l->sky == SK_SNOW ? .25f : .12f;
    un(l->night ? 0x8FA6DE : l->low_sun > .4f ? 0xFFB070 : 0xFFE9B0, g);
    float gs = (l->night ? .42f * (.25f + .75f * sinf(3.14159f * l->phase)) : .95f) * open, gr = l->night ? 250 : 330;
    for (int y = y0; y < y1; y++) {
        float v = y / (float)(H - 1), m[3];
        for (int k = 0; k < 3; k++) m[k] = v < .5f ? a[k] + (b[k] - a[k]) * v * 2 : b[k] + (c[k] - b[k]) * (v - .5f) * 2;
        for (int x = 0; x < W; x++) {
            float dx = x - SPX, dy = y - SPY, r2 = dx * dx + dy * dy, s = 0;
            if (r2 < gr * gr) { float r = sqrtf(r2), z = 1 - r / gr; s = gs * z * z * z * 1.25f; if (!l->night && r > SPR - 3) s += open * .55f * expf(-(r - SPR) * .055f); if (l->night && r > SPR - 2) s += gs * .5f * expf(-(r - SPR) * .09f); if (s > 1) s = 1; }
            int e = B4[y & 3][x & 3], R = m[0] + (g[0] - m[0]) * s + e * .5f, G = m[1] + (g[1] - m[1]) * s + e * .25f, Bl = m[2] + (g[2] - m[2]) * s + e * .5f;
            o[y * W + x] = c16(R > 255 ? 255 : R, G > 255 ? 255 : G, Bl > 255 ? 255 : Bl);
        }
    }
    if (y1 == H && l->night && open > .2f) {
        uint32_t s = 99;
        for (int i = 0; i < 260; i++) {
            s = s * 1103515245 + 12345; int x = (s >> 8) % W; s = s * 1103515245 + 12345; int y = (s >> 8) % 400; s = s * 1103515245 + 12345;
            float dx = x - SPX, dy = y - SPY; if (dx * dx + dy * dy < (SPR + 6) * (SPR + 6)) continue;
            int m = (s >> 8 & 255) < 26 ? 30 : 5 + (s >> 16) % 14; m *= open;
            uint16_t *d = &o[y * W + x], col = s >> 20 & 1 ? 0xE73F : 0xFF9C;
            *d = hxs_mix1(col, *d, m);
            if (m > 24 && x > 0 && x < W - 1 && y > 0) { d[-1] = hxs_mix1(col, d[-1], 8); d[1] = hxs_mix1(col, d[1], 8); d[-W] = hxs_mix1(col, d[-W], 8); d[W] = hxs_mix1(col, d[W], 8); }
        }
    }
}
static void moonlight(void) { if (T.night && moon_was != T.phase) { moon_was = T.phase; light_moon(moon_was); } }
void scene_set(const look_t *l, bool now)
{
    if (!ready || (any && !memcmp(l, paint_y <= H ? &N : &T, sizeof T))) return;
    if (any && !now) { N = *l; paint_y = 0; return; }
    L = T = *l; sk = 0; skf = 1; paint_y = H + 1; paint(sky[0], &T, 0, H);
    un((T.night ? NIGHT : DAY)[T.sky].hi, shine); un((T.night ? NIGHT : DAY)[T.sky].lo, shade);
    moonlight(); wet_fill = 60; any = true;
}
static void next_sky(void)                   // the new sky is ready: fade over to it
{
    if (paint_y > H || skf < 1) return;
    if (paint_y < H) { int e = LV_MIN(H, paint_y + 40); paint(sky[!sk], &N, paint_y, e); paint_y = e; return; }
    paint_y = H + 1; T = N; sk = !sk; skf = 0; L.night = T.night; L.sky = T.sky; moonlight();
}
void scene_spin(float px) { holding = true; rot += px / (6.2831853f * SPR); vrot = vrot * .6f + .4f * px / (6.2831853f * SPR) * 30; held = 0; }
void scene_let_go(void) { holding = false; held = 0; }

/* ------------------------------------------------------------------ parts -- */
static inline void blit_row(uint32_t *d, const uint16_t *s, int n, const uint32_t *lut, const uint8_t *at) { for (int i = 0; i < n; i++) { int a = at[s[i] & 63]; if (a) d[i] = a >= 32 ? lut[s[i] >> 8] : hxs_mix2(lut[s[i] >> 8], d[i], a); } }
static HXS_FAST void row_even(uint32_t *d, const uint16_t *s, int n, const uint32_t *lut, const uint8_t *at) { blit_row(d, s, n, lut, at); }
static HXS_FAST void row_odd(uint16_t *d, const uint16_t *s, int n, const uint32_t *lut, const uint8_t *at)
{
    for (int i = 0; i < n; i++, d += 2) { int a = at[s[i] & 63]; if (!a) continue; uint16_t c = lut[s[i] >> 8]; d[0] = hxs_mix1(c, d[0], a); d[1] = hxs_mix1(c, d[1], a); }
}
static void cloud(uint16_t *o, const tex_t *t, int px, int py, const uint32_t *lut, float op, bool wrap, int fade_y)
{
    if (op < .02f) return;
    uint8_t at[64], af[64]; for (int i = 0; i < 64; i++) at[i] = LV_MIN(i, 32) * op + .5f;
    if (wrap) { px %= t->w * 2; if (px > 0) px -= t->w * 2; }
    for (int y = LV_MAX(c0, py); y < LV_MIN(c1, py + t->h * 2); y++) {
        const uint16_t *s = t->t + ((y - py) >> 1) * t->w; const uint8_t *A = at;
        if (fade_y && y > fade_y) { int k = 32 - (y - fade_y) / 3; if (k <= 0) break; for (int i = 0; i < 64; i++) af[i] = at[i] * k >> 5; A = af; }
        for (int x = px; x < W; x += t->w * 2) {
            int i0 = x < 0 ? (-x + 1) >> 1 : 0, i1 = LV_MIN(t->w, (W - x) >> 1);
            if (i1 > i0) { if (x & 1) row_odd(o + y * W + x + i0 * 2, s + i0, i1 - i0, lut, A); else row_even((uint32_t *)(o + y * W + x + i0 * 2), s + i0, i1 - i0, lut, A); }
            if (!wrap) break;
        }
    }
}
static void sphere(uint16_t *o, float op)
{
    if (op < .02f) return;
    static uint16_t mlut[256], slut[256]; static bool lu; static int last = -1;
    int warm = T.low_sun * 8;
    if (!lu || warm != last) {
        for (int i = 0; i < 256; i++) {
            mlut[i] = c16(LV_MIN(255, i * 104 / 100), i * 101 / 100 > 255 ? 255 : i * 101 / 100, i * 95 / 100);
            float v = i / 255.f, g = v < .35f ? 60 + v / .35f * 80 : v < .7f ? 140 + (v - .35f) / .35f * 75 : 215 + (v - .7f) / .3f * 38, b = v < .5f ? 8 + v * 40 : 28 + (v - .5f) * 2 * 175;
            g -= warm * 5 * (1 - v * .5f); b *= 1 - warm * .06f;
            slut[i] = c16(LV_MIN(255, 190 + v * 130), LV_MAX(0, g), LV_MAX(0, b));
        }
        lu = true; last = warm;
    }
    int m = op * 32 + .5f, ru = (int)floorf(rot * mw), a1 = t_all * 5, a2 = t_all * 3.4f; ru = ((ru % mw) + mw) % mw;
    int s1 = (int)floorf(rot * 640), y0 = SPY - SPR, x0 = SPX - SPR;
    for (int y = LV_MAX(0, c0 - y0); y < LV_MIN(2 * SPR, c1 - y0); y++) {
        sp_t *p = sp + y * 2 * SPR; uint16_t *d = o + (y + y0) * W + x0;
        for (int x = 0; x < 2 * SPR; x++, p++, d++) {
            if (!p->cov) continue;
            uint16_t c;
            if (T.night) { int u = p->u - ru; if (u < 0) u += mw; c = mlut[moon[p->v * mw + u] * p->lit >> 8]; }
            else {
                int u = p->u * 8 / 9 - s1, v = p->v;                             // two layers of boiling surface sliding over each other
                int k = sun[((v + a2) & 255) << 8 | ((u + a1) & 255)] + sun[((v * 2 - a1) & 255) << 8 | ((u * 2 - a2 + 90) & 255)];
                c = slut[LV_MIN(255, (k * 150 >> 8) * p->limb / 255 * 9 / 10 + (p->limb >> 1) + 26)];
            }
            int a = p->cov * m >> 5;
            *d = a >= 32 ? c : hxs_mix1(c, *d, a);
        }
    }
}
/* rain in the air, snow */
typedef struct { float x, y, v, z; } dot_t;
static dot_t rn[170], sn[140];
static void falling(uint16_t *o, float dt)
{
    static bool on; if (!on) { for (int i = 0; i < 170; i++) rn[i] = (dot_t){ rr(0, W), rr(0, H), rr(820, 1250), rnd() }; for (int i = 0; i < 140; i++) sn[i] = (dot_t){ rr(0, W), rr(0, H), rr(34, 95), rnd() }; on = true; }
    int n = cl(L.rain) * 170; float sl = .06f + L.wind * .34f;
    uint16_t c = T.night ? c16(150, 172, 205) : c16(214, 226, 238);
    for (int i = 0; i < n; i++) {
        dot_t *p = &rn[i]; p->y += p->v * dt; p->x -= p->v * sl * dt;
        int len = 14 + p->z * 24, a = 5 + p->z * 10;
        if (p->y - len > H) { p->y = rr(-60, 0); p->x = rr(0, W * (1 + sl)); }
        for (int k = 0; k < len; k++) { int y = p->y - k, x = p->x + k * sl; if (x >= 0 && x < W && y >= 0 && y < H) { uint16_t *d = o + y * W + x; *d = hxs_mix1(c, *d, a * (len - k) / len + 1); } }
    }
    n = cl(L.snow) * 140;
    for (int i = 0; i < n; i++) {
        dot_t *p = &sn[i]; p->y += p->v * dt; p->x += (sinf(t_all * 1.1f + i) * 16 - L.wind * 70) * dt;
        if (p->y > H + 5) { p->y = -6; p->x = rr(0, W * 1.2f); } if (p->x < -6) p->x += W + 10;
        float r = 1.3f + p->z * 3.4f; int R = r + 1.5f;
        for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) {
            int X = p->x + x, Y = p->y + y; if (X < 0 || X >= W || Y < 0 || Y >= H) continue;
            float e = r - sqrtf(x * x + y * y) + .5f; if (e > 0) { uint16_t *d = o + Y * W + X; *d = hxs_mix1(0xFFFF, *d, cl(e / 1.6f) * (15 + p->z * 15)); }
        }
    }
}
/* lightning */
typedef struct { int16_t x0, y0, x1, y1; uint8_t w; } seg_t;
static seg_t sg[90]; static int nsg; static float bolt, next_ = 2.5f; static int strikes; static float near_v;
static void grow(float x, float y, float dir, float len, int w)
{
    while (len > 0 && nsg < 90 && y < 345) {
        float st = rr(9, 20), nx = x + (dir + rr(-1.1f, 1.1f)) * st * .75f, ny = y + st;
        sg[nsg++] = (seg_t){ x, y, nx, ny, w }; x = nx; y = ny; len -= st;
        if (w > 1 && rnd() < .20f) grow(x, y, dir + rr(-1.3f, 1.3f), len * rr(.25f, .5f), w - 1);
    }
}
static void dotmix(uint16_t *o, int x, int y, uint16_t c, int a) { if ((unsigned)x < W && y >= c0 && y < c1) { uint16_t *d = o + y * W + x; *d = hxs_mix1(c, *d, a); } }
static float glare;
static void lightning_go(float dt)
{
    if (L.storm > .5f && (next_ -= dt) < 0) {
        next_ = rr(3.5f, 10); near_v = rnd(); bolt = .42f; nsg = 0; strikes++;
        grow(rr(210, 600), rr(120, 170), rr(-.3f, .3f), 260, 3);
    }
    if (bolt > 0) {
        bolt -= dt;
        float f = bolt > .34f ? 1 : bolt > .29f ? .25f : bolt > .22f ? .9f : bolt / .22f * .8f; if (f < 0) f = 0;
        flash = f * (.45f + .4f * near_v); glare = f;
    } else { flash *= .8f; glare = 0; }
}
static void lightning(uint16_t *o)
{
    float f = glare; if (f <= 0) return;
    {
        for (int i = 0; i < nsg; i++) {
            seg_t *s = &sg[i]; if (s->y1 < c0 || s->y0 >= c1) continue;
            int n = LV_MAX(LV_ABS(s->x1 - s->x0), LV_ABS(s->y1 - s->y0)); if (!n) continue;
            for (int k = 0; k < n; k++) {
                int x = s->x0 + (s->x1 - s->x0) * k / n, y = s->y0 + (s->y1 - s->y0) * k / n;
                for (int g = -5; g <= 5; g++) dotmix(o, x + g, y, c16(140, 175, 255), f * (6 - LV_ABS(g)) * (s->w == 3 ? 1.7f : .8f));
                for (int g = 0; g < s->w; g++) dotmix(o, x + g - s->w / 2, y, 0xFFFF, f * 32);
            }
        }
    }
}
int scene_strikes(float *n) { *n = near_v; return strikes; }
/* water on the glass: every drop is a little lens showing the scene upside down */
#define ND 120
typedef struct { float x, y, r, vy, wob; } drop_t;
static drop_t dr[ND]; static int nd;
static void wet(uint16_t *o, float dt)
{
    static float add; float want = cl(L.rain * 1.3f);
    add += dt * (6 + 26 * want) * (want > .05f);
    if (wet_fill) { if (want > .05f) add += wet_fill; wet_fill = 0; }
    while (add > 1) {
        add -= 1;
        if (nd < ND * (.45f + .55f * want)) { float q = rnd(); dr[nd++] = (drop_t){ rr(4, W - 4), rr(6, H - 4), 2 + q * q * q * 11, 0, rr(0, 6) }; }
        else { int i = rnd() * nd; if (dr[i].r < 13) dr[i].r += rr(.2f, .9f); }
    }
    for (int i = 0; i < nd; i++) {
        drop_t *d = &dr[i];
        if (want < .05f) d->r -= dt * .9f;
        if (d->r > 10.5f) {                                    // heavy enough to run: stops and starts, eats smaller drops, leaves beads behind
            float go = sinf(t_all * 1.7f + d->wob) > -.35f ? 60 + (d->r - 10.5f) * 90 : 4; d->vy += (go - d->vy) * dt * 3;
            float y0 = d->y; d->y += d->vy * dt; d->x += sinf(d->y * .05f + d->wob) * d->vy * dt * .12f; d->r -= d->vy * dt * .006f;
            if ((int)(y0 / 19) != (int)(d->y / 19) && nd < ND) dr[nd++] = (drop_t){ d->x + rr(-1.5f, 1.5f), d->y - d->r * 1.6f, rr(1.4f, 2.8f), 0, rr(0, 6) };
            for (int k = 0; k < nd; k++) if (k != i && dr[k].r < d->r && dr[k].y > d->y - d->r && fabsf(dr[k].x - d->x) < d->r && fabsf(dr[k].y - d->y) < d->r) { d->r = LV_MIN(16.f, d->r + dr[k].r * .12f); dr[k].r = 0; }
        } else d->vy = 0;
        if (d->r < 1.2f || d->y > H + 16) { dr[i--] = dr[--nd]; continue; }
    }
    for (int i = 0; i < nd; i++) {
        drop_t *d = &dr[i]; float r = d->r, ry = r * (1.12f + d->vy * .0022f); int R = r + 1, RY = ry + 1;
        for (int y = -RY; y <= RY; y++) for (int x = -R; x <= R; x++) {
            int X = d->x + x, Y = d->y + y; if ((unsigned)X >= W || (unsigned)Y >= H) continue;
            float u = x / r, v = y / ry; if (y < 0) u *= 1 + .16f * -v; float q = u * u + v * v; if (q >= 1) continue;
            float e = (1 - sqrtf(q)) * r, k = 3.2f + q * 6;
            int sx = LV_CLAMP(0, (int)(d->x - x * k), W - 1), sy = LV_CLAMP(0, (int)(d->y - y * k), H - 1);
            uint16_t c = o[sy * W + sx];
            float li = v * .42f - .10f;                                          // bright below, dark above
            float hx = u + .36f, hy = v + .42f, h = 1 - (hx * hx + hy * hy) * 9; if (h > 0 && r > 3) li = LV_MAX(li, h * .95f);
            c = li > 0 ? hxs_mix1(0xFFFF, c, LV_MIN(.95f, li) * 32) : hxs_mix1(0, c, LV_MIN(.6f, -li * 1.1f) * 32);
            uint16_t *t = o + Y * W + X; *t = hxs_mix1(c, *t, cl(e) * 30);
        }
    }
}
/* the sky darkens a little behind the words on the left and under the status bar, or white text would drown in white clouds */
static float dim_;
static HXS_FAST void dim(uint16_t *o)
{
    int s = dim_ * 32; if (s < 8) return;
    static uint8_t kx[150]; for (int x = 0; x < 150; x++) { float f = 1 - x / 150.f; kx[x] = f * f * (3 - 2 * f) * 255; }
    for (int y = c0; y < LV_MIN(312, c1); y++) {
        uint32_t *d = (uint32_t *)(o + y * W); int v = y > 270 ? (312 - y) * 6 : 255; static const uint8_t B[4][4] = { {0, 16, 4, 20}, {24, 8, 28, 12}, {6, 22, 2, 18}, {30, 14, 26, 10} }; const uint8_t *r = B[y & 3];
        for (int x = 0; x < 150; x++) { int m = (kx[x] * v * s >> 16) + r[x & 3]; m >>= 5; if (m) d[x] = hxs_mix2(0x18E418E4, d[x], m); }
        int t = y < 56 ? (56 - y) * s / 80 : 0; if (t > 31) for (int x = 0; x < W / 2; x++) d[x] = hxs_mix2(0x18E418E4, d[x], t >> 5);
    }
}
/* ------------------------------------------------------------------ frame -- */
static HXS_FAST void mixcopy(uint32_t *o, const uint32_t *a, const uint32_t *b, int n, int m) { for (int i = 0; i < n; i++) o[i] = hxs_mix2(b[i], a[i], m); }
void scene_step(uint16_t *o, float dt)
{
    if (!ready || !any) return;
    if (dt > .1f) dt = .1f;
    t_all += dt;
    float e = 1 - expf(-dt * 1.6f);
    #define EZ(f) L.f += (T.f - L.f) * e
    EZ(clouds); EZ(rain); EZ(snow); EZ(fog); EZ(storm); EZ(wind); EZ(low_sun);
    const pal_t *p = (T.night ? NIGHT : DAY) + T.sky; float hi[3], lo[3]; un(p->hi, hi); un(p->lo, lo);
    if (T.low_sun > 0 && T.sky <= SK_CLOUDS) { hi[1] -= 46 * T.low_sun; hi[2] -= 88 * T.low_sun; lo[0] += 40 * T.low_sun; lo[1] -= 24 * T.low_sun; }
    for (int k = 0; k < 3; k++) { shine[k] += (hi[k] - shine[k]) * e; shade[k] += (lo[k] - shade[k]) * e; }
    // spin: keeps going after a flick, then drifts back to face us
    if (!holding) { rot += vrot * dt; vrot *= expf(-dt * 1.1f); held += dt; if (held > 2.5f) { rot -= floorf(rot + .5f); if (T.night) rot += (.018f * sinf(t_all * .35f) - rot) * (1 - expf(-dt * .8f)); } }
    if (!T.night && !holding) rot += dt * .012f;

    lightning_go(dt); next_sky();
    if (skf < 1) { skf += dt * .9f; if (skf > 1) skf = 1; }
    uint32_t lut[32], far_[32];
    for (int i = 0; i < 32; i++) {
        float f = i / 31.f; f = f * f * .35f + f * .65f; int c[3], d[3]; float s = LV_MIN(1.f, flash);
        for (int k = 0; k < 3; k++) { float v = shade[k] + (shine[k] - shade[k]) * f; v += (235 - v) * s * (.35f + .5f * f); c[k] = LV_CLAMP(0, (int)v, 255); d[k] = LV_CLAMP(0, (int)(v * .82f), 255); }
        lut[i] = dbl(c16(c[0], c[1], c[2])); far_[i] = dbl(c16(d[0], d[1], d[2]));
    }
    float c = L.clouds, bad = cl(L.rain * 1.2f + L.storm + L.snow * .7f + L.fog), sp_op = 1 - cl((c - .55f) * 1.6f) * .62f; sp_op *= 1 - cl(bad * 1.25f);
    float drift = t_all * (5 + L.wind * 40), sway = sinf(t_all * .21f) * 11;
    { float w = T.night ? .12f : T.sky == SK_CLEAR ? .10f : T.sky == SK_SNOW || T.sky == SK_FOG ? .52f : .38f; dim_ += (w * 32 - dim_) * e; if (dim_ > 1) dim_ = 1; }
    for (c0 = 0; c0 < H; c0 += 40) {
    c1 = c0 + 40; int at = c0 * W, cnt = 40 * W;
    if (skf < 1) mixcopy((uint32_t *)(o + at), (uint32_t *)(sky[!sk] + at), (uint32_t *)(sky[sk] + at), cnt / 2, skf * 32); else memcpy(o + at, sky[sk] + at, cnt * 2);
    if (T.night && T.sky <= SK_CLOUDS) for (int i = 0; i < 22; i++) {
        int x = (i * 7919 + 131) % W, y = (i * 4093 + 57) % 300; float dx = x - SPX, dy = y - SPY; if (dx * dx + dy * dy < 12500) continue;
        float s = sinf(t_all * (1.1f + i % 5 * .35f) + i * 2) * .5f + .5f; int a = s * s * 26 * (1 - cl(L.clouds) * .8f);
        dotmix(o, x, y, 0xFFFF, a); dotmix(o, x + 1, y, 0xFFFF, a / 3); dotmix(o, x - 1, y, 0xFFFF, a / 3); dotmix(o, x, y + 1, 0xFFFF, a / 3); dotmix(o, x, y - 1, 0xFFFF, a / 3);
    }
    if (flash > .04f) { int m = LV_MIN(20.f, flash * 15) * 32; uint32_t w = dbl(c16(190, 205, 240)); uint32_t *d = (uint32_t *)o; for (int y = c0; y < c1; y++) { int k = (m * (H + 60 - y) / (H + 60) + (y * 5 & 3) * 8) >> 5; if (k) for (int i = 0; i < W / 2; i++) d[y * W / 2 + i] = hxs_mix2(w, d[y * W / 2 + i], k); } }
    cloud(o, &band, -(int)(drift * .5f) - 300, 6, far_, cl((c - .62f) * 2.2f) * .62f * (1 - bad), true, 0);         // high, far away
    sphere(o, sp_op);
    lightning(o);
    cloud(o, &band, -(int)(drift * .7f), bad > .5f ? -46 : -110, far_, cl(bad * 1.3f + (c - .9f) * 3), true, 0);
    cloud(o, &cb, SPX - 306 + (int)(sway * .8f), SPY - 8, far_, cl((c - .42f) * 3), false, 0);
    cloud(o, &ca, SPX - 172 + (int)(sway + cl((c - .5f) * 2) * -44), SPY - 28 + (int)(bad * -34), lut, cl((c - .12f) * 4.f), false, 0);
    cloud(o, &cb, SPX + 26 - (int)(sway * 1.3f), SPY - 46 + (int)(bad * -18), lut, cl((c - .60f) * 4), false, 0);
    if (L.fog > .02f) { uint32_t w = lut[27], *d = (uint32_t *)o; for (int y = c0; y < c1; y++) { int k = L.fog * (8 + 15 * y / H); for (int i = 0; i < W / 2; i++) d[y * W / 2 + i] = hxs_mix2(w, d[y * W / 2 + i], k); }
        cloud(o, &band, -(int)(drift * 1.1f), 96, lut, L.fog * .34f, true, 0); cloud(o, &band, -(int)(drift * 1.9f) - 420, 214, lut, L.fog * .40f, true, 0); cloud(o, &band, -(int)(drift * 1.4f) - 170, 320, lut, L.fog * .30f, true, 0); }
    dim(o);
    }
    c0 = 0; c1 = H;
    falling(o, dt);
    if (L.rain > .03f || nd) wet(o, dt);
}
/* requests from the screen side. The screen never waits: the drawing side copies them and tries again if it caught one half written. */
static struct { look_t l; bool now, held; float px; } rq; static volatile uint32_t rq_n; static float px_done; static bool was_held;
#define RQ(x) do { rq_n++; __sync_synchronize(); x; __sync_synchronize(); rq_n++; } while (0)
void scene_ask(const look_t *l, bool now) { RQ(rq.l = *l; rq.now = now); }
void scene_ask_spin(float px) { RQ(rq.px += px; rq.held = true); }
void scene_ask_release(void) { RQ(rq.held = false); }
void scene_asked(void)
{
    uint32_t a = rq_n; if ((a & 1) || a == rq_seen) return;
    __sync_synchronize(); typeof(rq) c = rq; __sync_synchronize();
    if (rq_n != a) return;
    rq_seen = a; scene_set(&c.l, c.now);
    if (c.px != px_done) { scene_spin(c.px - px_done); px_done = c.px; }
    if (was_held && !c.held) scene_let_go();
    was_held = c.held;
}
