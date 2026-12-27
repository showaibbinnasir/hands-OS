#include "r3d.h"
#include "../media/media.h"
#include <math.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_attr.h"
#else
#define IRAM_ATTR
#endif
extern const uint8_t _binary_robo_board_bin_start[], _binary_robo_board_bin_end[], _binary_robo_board_jpg_start[], _binary_robo_board_jpg_end[];
bool pic_skin(const uint8_t *f, const uint8_t *end, uint16_t *out, int w, int h);      // ui_art.c: the JPEG decoder that is already there
typedef struct { int16_t p[3]; int8_t n[3]; uint8_t m; uint16_t t[2]; } vtx_t;
typedef struct { float x, y, z; int16_t u, v; uint8_t s; } out_t;                    // z: 1 / distance
typedef struct { uint16_t a, b, c, col; } face_t;
#define FOCAL 4.331f                          // 26 degrees from top to bottom
#define DV 5200
#define DF 8200
static const vtx_t *VX; static const uint16_t *IX; static int nv, nf, AT;
static uint16_t *skin, *skin2, *strip[2]; static out_t *O; static volatile bool ok;
static vtx_t *mesh, *dv; static face_t *df; static int ndv, ndf; static r3_t made;
/* Every core first sorts its half of the faces into strips of the picture, then the strips are painted one by one. A strip fits into the fast cache. */
#define ROWS 24
#define NBAND 34
#define NODES 26000
typedef struct { uint16_t face; uint16_t next; } node_t; static node_t *bins; static uint16_t head[2][NBAND]; static int nband; static volatile int turn_;                    // wires, parts and marks, made for every picture

bool pic_unzip(const uint8_t *z, int zn, void *out, int n);
float hole_x(int p) { return 82.8f - (19 - p % 20) * 2.54f; }
float hole_y(int p) { return p < 20 ? 54.37f : 56.91f; }
bool r3_ready(void) { return ok; }
bool r3_load(void)
{
    if (ok) return true;
    uint32_t len, h[4]; memcpy(&len, _binary_robo_board_bin_start, 4); uint8_t *raw = BIG_ALLOC(len);        // the model is packed: its size, then zlib
    if (!raw || !pic_unzip(_binary_robo_board_bin_start + 4, _binary_robo_board_bin_end - _binary_robo_board_bin_start - 4, raw, len)) { if (raw) BIG_FREE(raw); return false; }
    memcpy(h, raw, 16); nv = h[1]; nf = h[2]; AT = h[3];
    size_t n = nv * sizeof *VX + nf * 6; mesh = BIG_ALLOC(n); if (!mesh) { BIG_FREE(raw); return false; }
    memcpy(mesh, raw + 16, n); BIG_FREE(raw); VX = mesh; IX = (const uint16_t *)(VX + nv);      // lined up in memory, which the file may not be
    skin = BIG_ALLOC(AT * AT * 2); skin2 = BIG_ALLOC(AT * AT / 2); O = BIG_ALLOC((nv + DV) * sizeof *O); dv = BIG_ALLOC(DV * sizeof *dv); df = BIG_ALLOC(DF * sizeof *df); bins = BIG_ALLOC(2 * NODES * sizeof *bins); for (int i = 0; i < 2; i++) strip[i] = BIG_ALLOC(1488 * ROWS * 4);
    if (!skin || !skin2 || !O || !dv || !df || !bins || !strip[0] || !strip[1] || !pic_skin(_binary_robo_board_jpg_start, _binary_robo_board_jpg_end, skin, AT, AT)) { r3_free(); return false; }
    for (int y = 0; y < AT / 2; y++) for (int x = 0; x < AT / 2; x++) {
        const uint16_t *s = skin + y * 2 * AT + x * 2; uint32_t c = 0;
        for (int k = 0; k < 4; k++) { uint32_t q = s[(k >> 1) * AT + (k & 1)]; c += (q | q << 16) & 0x07E0F81F; }
        c = (c + 0x00401002) >> 2 & 0x07E0F81F; skin2[y * AT / 2 + x] = c | c >> 16;
    }
    __sync_synchronize(); ok = true; return true;
}
void r3_free(void)
{
    ok = false;
    void **p[] = { (void **)&skin, (void **)&skin2, (void **)&O, (void **)&dv, (void **)&df, (void **)&strip[0], (void **)&strip[1], (void **)&mesh, (void **)&bins };
    for (int i = 0; i < 9; i++) { if (*p[i]) BIG_FREE(*p[i]); *p[i] = NULL; }
    ndf = 0; made.w = 0;
}

/* ------------------------------------------------------------------ camera */
typedef struct { float ca, sa, ct, st, f, ox, oy, cx, cy, cz, d; } cam_t;
static cam_t cam_of(const r3_t *s) { return (cam_t){ cosf(s->yaw), sinf(s->yaw), cosf(s->tilt), sinf(s->tilt), s->h * .5f * FOCAL, s->w * .5f, s->h * .5f, s->cx, s->cy, s->cz, s->dist }; }
static inline void turn(const cam_t *c, float x, float y, float z, float *X, float *Y, float *Z)
{
    *X = x * c->ca + z * c->sa; float q = z * c->ca - x * c->sa;
    *Y = y * c->ct - q * c->st; *Z = y * c->st + q * c->ct;
}
bool r3_spot(const r3_t *s, float x, float y, float z, float *sx, float *sy)
{
    cam_t c = cam_of(s); float X, Y, Z; turn(&c, x - c.cx, y - c.cy, z - c.cz, &X, &Y, &Z);
    float w = c.d - Z; if (w < 5) w = 5;
    *sx = c.ox + c.f * X / w; *sy = c.oy + c.f * Y / w;
    return c.ca * c.ct > .12f;
}
float r3_fit(const r3_t *s, float w, float h) { float a = h * .5f * FOCAL, b = w * .5f * FOCAL * s->h / s->w; return a > b ? a : b; }

/* ------------------------------------------------- parts, wires and marks */
static uint16_t rgb(uint32_t c) { return (c >> 8 & 0xF800) | (c >> 5 & 0x7E0) | (c >> 3 & 31); }
static int pt(float x, float y, float z, float nx, float ny, float nz, int m)
{
    if (ndv >= DV) return DV - 1;
    float l = sqrtf(nx * nx + ny * ny + nz * nz); l = l > 0 ? 127 / l : 0;
    dv[ndv] = (vtx_t){ { x * 256, y * 256, z * 256 }, { nx * l, ny * l, nz * l }, m, { 0, 0 } };
    return ndv++;
}
static void fc(int a, int b, int c, uint16_t col) { if (ndf < DF) df[ndf++] = (face_t){ a, b, c, col }; }
static void quad(int a, int b, int c, int d, uint16_t k) { fc(a, b, c, k); fc(a, c, d, k); }
enum { SHINY = 1, DULL = 0, GLOW = 4 };
static void bx(float x, float y, float z, float w, float h, float d, uint32_t c, int m)       // centre and size
{
    uint16_t k = rgb(c);
    for (int ax = 0; ax < 3; ax++) for (int s = -1; s < 2; s += 2) {
        float n[3] = { 0 }; n[ax] = s; int v[4];
        for (int i = 0; i < 4; i++) {
            float e[3]; e[ax] = s; e[(ax + 1) % 3] = (i == 1 || i == 2) ? 1 : -1; e[(ax + 2) % 3] = i > 1 ? 1 : -1;
            v[i] = pt(x + e[0] * w / 2, y + e[1] * h / 2, z + e[2] * d / 2, n[0], n[1], n[2], m);
        }
        quad(v[0], v[1], v[2], v[3], k);
    }
}
typedef struct { float x, y, z; } v3;
static v3 sub(v3 a, v3 b) { return (v3){ a.x - b.x, a.y - b.y, a.z - b.z }; }
static v3 crs(v3 a, v3 b) { return (v3){ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static v3 unit(v3 a) { float l = sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); return l > 0 ? (v3){ a.x / l, a.y / l, a.z / l } : (v3){ 0, 0, 1 }; }
static void rod(v3 a, v3 b, float r0, float r1, uint32_t c, int m, int n, bool caps)
{
    v3 d = unit(sub(b, a)), u = unit(crs(d, fabsf(d.z) < .8f ? (v3){ 0, 0, 1 } : (v3){ 1, 0, 0 })), w = crs(d, u); uint16_t k = rgb(c);
    int A[33], B[33], ca = 0, cb = 0;
    for (int i = 0; i < n; i++) {
        float t = i * 6.28318f / n, p = cosf(t), q = sinf(t); v3 e = { u.x * p + w.x * q, u.y * p + w.y * q, u.z * p + w.z * q };
        A[i] = pt(a.x + e.x * r0, a.y + e.y * r0, a.z + e.z * r0, e.x, e.y, e.z, m); B[i] = pt(b.x + e.x * r1, b.y + e.y * r1, b.z + e.z * r1, e.x, e.y, e.z, m);
    }
    for (int i = 0; i < n; i++) quad(A[i], A[(i + 1) % n], B[(i + 1) % n], B[i], k);
    if (!caps) return;
    ca = pt(a.x, a.y, a.z, -d.x, -d.y, -d.z, m); cb = pt(b.x, b.y, b.z, d.x, d.y, d.z, m);
    int A2[33], B2[33];
    for (int i = 0; i < n; i++) { vtx_t *s = &dv[A[i]], *t = &dv[B[i]]; A2[i] = pt(s->p[0] / 256.f, s->p[1] / 256.f, s->p[2] / 256.f, -d.x, -d.y, -d.z, m); B2[i] = pt(t->p[0] / 256.f, t->p[1] / 256.f, t->p[2] / 256.f, d.x, d.y, d.z, m); }
    for (int i = 0; i < n; i++) { fc(ca, A2[i], A2[(i + 1) % n], k); fc(cb, B2[i], B2[(i + 1) % n], k); }
}
static void rody(float x, float y0, float y1, float z, float r, uint32_t c, int m) { rod((v3){ x, y0, z }, (v3){ x, y1, z }, r, r, c, m, r > 1.5f ? 24 : 10, true); }
static void rodz(float x, float y, float z0, float z1, float r, uint32_t c, int m) { rod((v3){ x, y, z0 }, (v3){ x, y, z1 }, r, r, c, m, 28, true); }
static void dome(float x, float y, float z, float r, uint32_t c, int m)       // the round end of an LED, pointing down
{
    int prev[24], cur[24]; uint16_t k = rgb(c);
    for (int j = 0; j <= 6; j++) {
        float t = j * 1.5708f / 6, q = cosf(t), h = sinf(t);
        for (int i = 0; i < 24; i++) { float a = i * 6.28318f / 24, X = cosf(a) * q, Z = sinf(a) * q; cur[i] = pt(x + X * r, y + h * r, z + Z * r, X, h, Z, m); }
        if (j) for (int i = 0; i < 24; i++) quad(prev[i], prev[(i + 1) % 24], cur[(i + 1) % 24], cur[i], k);
        memcpy(prev, cur, sizeof cur);
    }
}
static void tube(const v3 *p, int n, float r, uint32_t c)                       // a smooth wire through n points
{
    enum { S = 7, R = 8 }; int last[R], cur[R]; uint16_t k = rgb(c); v3 u = { 1, 0, 0 };
    for (int i = 0; i < n - 1; i++) for (int s = i ? 1 : 0; s <= S; s++) {
        v3 a = p[i ? i - 1 : 0], b = p[i], d = p[i + 1], e = p[i + 2 < n ? i + 2 : n - 1]; float t = (float)s / S, t2 = t * t, t3 = t2 * t;
        #define CR(q) (.5f * (2 * b.q + (d.q - a.q) * t + (2 * a.q - 5 * b.q + 4 * d.q - e.q) * t2 + (3 * b.q - a.q - 3 * d.q + e.q) * t3))
        #define CD(q) (.5f * ((d.q - a.q) + 2 * (2 * a.q - 5 * b.q + 4 * d.q - e.q) * t + 3 * (3 * b.q - a.q - 3 * d.q + e.q) * t2))
        v3 o = { CR(x), CR(y), CR(z) }, g = unit((v3){ CD(x), CD(y), CD(z) }), w = unit(crs(g, u)); u = crs(w, g);
        for (int j = 0; j < R; j++) { float f = j * 6.28318f / R, P = cosf(f), Q = sinf(f); v3 m = { u.x * P + w.x * Q, u.y * P + w.y * Q, u.z * P + w.z * Q }; cur[j] = pt(o.x + m.x * r, o.y + m.y * r, o.z + m.z * r, m.x, m.y, m.z, DULL); }
        if (i || s) for (int j = 0; j < R; j++) quad(last[j], last[(j + 1) % R], cur[(j + 1) % R], cur[j], k);
        memcpy(last, cur, sizeof cur);
    }
}
static const uint32_t MARK[] = { 0xFFFFFF, 0x7F8796, 0x15130F, 0x3B82FF, 0xFFAE00, 0xFF3B2A };
static bool same(const r3_t *a, const r3_t *b)
{
    if (a->w != b->w || a->part != b->part || a->extra != b->extra || a->px != b->px || a->py != b->py || a->nwire != b->nwire || memcmp(a->mark, b->mark, NPIN)) return false;
    for (int i = 0; i < a->nwire; i++) if (a->wire[i].pin != b->wire[i].pin || a->wire[i].end != b->wire[i].end || a->wire[i].state != b->wire[i].state || a->wire[i].col != b->wire[i].col) return false;
    return true;
}
static void things(const r3_t *s)
{
    if (ndf && same(s, &made)) return;
    made = *s; ndv = ndf = 0;
    for (int i = 0; i < NPIN; i++) {                 // a square frame around every hole
        int k = s->mark[i]; bool big = k >= MK_HINT; float x = hole_x(i), y = hole_y(i), z = big ? 4.62f : 4.5f, a = big ? .62f : .5f, b = big ? 1.29f : k == MK_USED ? 1.15f : .98f; int v[8];
        for (int j = 0; j < 4; j++) { float p = j == 1 || j == 2 ? 1 : -1, q = j > 1 ? 1 : -1; v[j] = pt(x + p * a, y + q * a, z, 0, 0, 1, GLOW); v[j + 4] = pt(x + p * b, y + q * b, z, 0, 0, 1, GLOW); }
        for (int j = 0; j < 4; j++) quad(v[j], v[(j + 1) % 4], v[(j + 1) % 4 + 4], v[j + 4], rgb(MARK[k]));
    }
    if (!s->part || !s->extra) return;
    float x = s->px, y = s->py; const uint32_t W = 0x9A958C; v3 e[4] = { { 0 } };
    if (s->part == PT_LED) {
        float z = 4, R = y - 7.2f; static const uint32_t B[] = { 0xF2604D, 0xF2604D, 0x7A4A22, 0xC79A3A };
        rody(x - 1.27f, y - 3, y + 1, z, .32f, W, SHINY); rody(x + 1.27f, y - 4.5f, y + 1, z, .32f, W, SHINY);
        rody(x, y + .6f, y + 1.8f, z, 3.3f, 0xB93A2A, DULL); rody(x, y + 1.8f, y + 5, z, 2.75f, 0xF2503C, SHINY); dome(x, y + 5, z, 2.75f, 0xF2503C, SHINY);
        rody(x + 1.27f, R - 1.9f, R + 1.9f, z, .95f, 0xD9A866, DULL); for (int i = 0; i < 4; i++) rody(x + 1.27f, R - 1.35f + i * .75f, R - 1 + i * .75f, z, 1.0f, B[i], DULL);
        rody(x + 1.27f, R + 1.9f, y - 4.5f, z, .25f, W, SHINY);
        e[0] = (v3){ x - 1.27f, y - 3, z }; e[1] = (v3){ x + 1.27f, R - 1.9f, z };
    } else if (s->part == PT_BUTTON) {
        bx(x, y + 3, 3.5f, 8, 8, 3.4f, 0x33302B, DULL); rodz(x, y + 3, 5.2f, 7.6f, 2.4f, 0xF2503C, DULL);
        for (int i = 0; i < 2; i++) { float d = i ? 2 : -2; rody(x + d, y - 3, y, 3, .32f, W, SHINY); e[i] = (v3){ x + d, y - 3, 3 }; }
    } else if (s->part == PT_SERVO) {
        bx(x, y + 4.5f, 5, 15, 8, 9, 0x2590CC, DULL); bx(x, y + 4.5f, 7.6f, 21, 8, 1.1f, 0x2590CC, DULL); rodz(x + 3.6f, y + 4.5f, 9.5f, 12, 3.4f, 0x146E9C, DULL);
        bx(x - .4f, y + 4.5f, 12.6f, 11, 2.3f, 1.1f, 0xF6F4EF, DULL); rodz(x + 3.6f, y + 4.5f, 12, 13.4f, 1.7f, 0xF6F4EF, DULL); bx(x, y + .3f, 4, 4.6f, 1.2f, 1.8f, 0x26231F, DULL);
        for (int i = 0; i < 3; i++) e[i] = (v3){ x + (i - 1) * 1.5f, y - .2f, 4 };
    } else {
        bx(x, y + 5, 3, 24, 10.5f, 1, 0x147CB0, DULL);
        for (int i = 0; i < 2; i++) { float d = i ? 6.4f : -6.4f; rodz(x + d, y + 5.4f, 3.5f, 9.5f, 4.1f, 0xD6D3CC, SHINY); rodz(x + d, y + 5.4f, 9.5f, 9.7f, 3.4f, 0x2F2C28, DULL); }
        for (int i = 0; i < 4; i++) { float d = i * 2 - 3; rody(x + d, y - 2.6f, y + .6f, 3.8f, .3f, W, SHINY); e[i] = (v3){ x + d, y - 2.6f, 3.8f }; }
    }
    for (int i = 0; i < s->nwire; i++) {
        const wire_t *w = &s->wire[i]; v3 q = e[w->end]; float X = hole_x(w->pin), Y = hole_y(w->pin);
        if (w->state == WR_OFF) { v3 p[3] = { { q.x, q.y + .6f, q.z }, { q.x, q.y - 1.2f, q.z + .2f }, { q.x, q.y - 2.4f, q.z + .6f } }; tube(p, 3, .5f, w->col); continue; }
        float up = w->state == WR_NEAR ? 4.5f : 0, Z = 4.7f + up;
        bx(X, Y, Z + 1.9f, 1.9f, 1.9f, 3.8f, 0x24221F, DULL); if (up) bx(X, Y, Z - 1.2f, .6f, .6f, 2.6f, 0xD9B25A, SHINY);
        v3 p[6] = { { X, Y, Z + 3.6f }, { X, Y + .8f, Z + 5.6f }, { X * .8f + q.x * .2f, Y + 4.5f, Z * .7f + 5.8f }, { q.x * .8f + X * .2f, (Y + q.y) / 2 + 2, q.z + 4 + up * .3f }, { q.x, q.y - 1.6f, q.z + .5f }, { q.x, q.y + .6f, q.z } };
        tube(p, 6, .55f, w->col);
    }
}

/* ----------------------------------------------------------------- drawing */
static struct { const r3_t *s; uint16_t *out; cam_t c; float z0, zk; int k, W, H; const uint16_t *tex; int tw, sh; } J;
static inline int up(float x) { int i = (int)x; return i + (x > i); }
static uint8_t light(float nx, float ny, float nz, int m)        // nx, ny, nz: already turned towards the camera
{
    if (m == 3) return 32;
    if (m == GLOW) return 32;
    float d = nx * -.30f + ny * -.52f + nz * .80f, h = nx * -.17f + ny * -.29f + nz * .94f;
    float l = .50f + .10f * nz + (d > 0 ? .42f * d : 0);
    if (m == 1 || m == 2) { l = .42f + .30f * (d > 0 ? d : 0) + .12f * nz; if (h > 0) { h *= h; h *= h; h *= h; l += .45f * h; } }
    int v = l * 32; return v < 4 ? 4 : v > 32 ? 32 : v;
}
static void IRAM_ATTR points(int part)
{
    const cam_t *c = &J.c; int all = nv + ndv, a = part ? all / 2 : 0, b = part ? all : all / 2; float f = c->f * J.k, ox = c->ox * J.k, oy = c->oy * J.k;
    for (int i = a; i < b; i++) {
        const vtx_t *v = i < nv ? &VX[i] : &dv[i - nv]; out_t *o = &O[i]; float X, Y, Z, nx, ny, nz;
        turn(c, v->p[0] * (1 / 256.f) - c->cx, v->p[1] * (1 / 256.f) - c->cy, v->p[2] * (1 / 256.f) - c->cz, &X, &Y, &Z);
        float w = c->d - Z; if (w < 6) { o->z = 0; continue; }
        float q = 1 / w; o->x = ox + X * f * q; o->y = oy + Y * f * q; o->z = (q - J.z0) * J.zk; if (o->z < 1) o->z = 1; if (o->z > 65500) o->z = 65500;
        turn(c, v->n[0] * (1 / 127.f), v->n[1] * (1 / 127.f), v->n[2] * (1 / 127.f), &nx, &ny, &nz); o->s = light(nx, ny, nz, v->m);
        o->u = v->t[0] >> 1; o->v = v->t[1] >> 1;           // 1/8 of a skin pixel
    }
}
static inline void IRAM_ATTR span(uint16_t *d, uint16_t *zb, int n, float z, float dz, int u, int v, int s, int du, int dv_, int ds, const uint16_t *tex, int tw, int sh, uint16_t col)
{
    int zi = z * 256, dzi = dz * 256;
    if (!tex) { uint32_t c = (col | (uint32_t)col << 16) & 0x07E0F81F; for (; n > 0; n--, d++, zb++, zi += dzi, s += ds) { int q = (uint32_t)zi >> 8; if (q > *zb) { *zb = q; uint32_t t = c * ((uint32_t)s >> 16) >> 5 & 0x07E0F81F; *d = t | t >> 16; } } return; }
    for (; n > 0; n--, d++, zb++, zi += dzi, u += du, v += dv_, s += ds) {
        int q = (uint32_t)zi >> 8; if (q <= *zb) continue;
        *zb = q; uint32_t t = tex[(v >> sh) * tw + (u >> sh)]; t = ((t | t << 16) & 0x07E0F81F) * ((uint32_t)s >> 16) >> 5 & 0x07E0F81F; *d = t | t >> 16;
    }
}
static void IRAM_ATTR face(const out_t *a, const out_t *b, const out_t *c, uint16_t col, bool tex, uint16_t *cb, uint16_t *zb, int y0, int y1)
{
    if (a->z == 0 || b->z == 0 || c->z == 0) return;
    float area = (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y);
    if (tex) { if (area >= -.01f) return; } else if (fabsf(area) < .01f) return;                // the model is closed, so its back sides never show
    float top = fminf(a->y, fminf(b->y, c->y)), bot = fmaxf(a->y, fmaxf(b->y, c->y));
    int ya = up(top - .5f), yb = up(bot - .5f); if (ya < y0) ya = y0; if (yb > y1) yb = y1; if (ya >= yb) return;
    int W = J.W; if (fmaxf(a->x, fmaxf(b->x, c->x)) < 0 || fminf(a->x, fminf(b->x, c->x)) > W) return;
    float k = 1 / area, x1 = b->x - a->x, y1_ = b->y - a->y, x2 = c->x - a->x, y2 = c->y - a->y;
    #define GR(q, gx, gy) float gx, gy; { float p = (float)b->q - a->q, r = (float)c->q - a->q; gx = (p * y2 - r * y1_) * k; gy = (r * x1 - p * x2) * k; }
    GR(z, zx, zy) GR(s, sx, sy) GR(u, ux, uy) GR(v, vx, vy)
    const out_t *P[3] = { a, b, c }; int sh = J.sh, su = sx * 65536;
    float ulo = 0, uhi = 32767, vlo = 0, vhi = 32767; if (tex) { ulo = fminf(a->u, fminf(b->u, c->u)); uhi = fmaxf(a->u, fmaxf(b->u, c->u)); vlo = fminf(a->v, fminf(b->v, c->v)); vhi = fmaxf(a->v, fmaxf(b->v, c->v)); }
    for (int y = ya; y < yb; y++) {
        float Y = y + .5f, l = 1e9f, r = -1e9f;
        for (int i = 0; i < 3; i++) {
            const out_t *p = P[i], *q = P[(i + 1) % 3];
            if ((p->y <= Y) == (q->y <= Y)) continue;
            float x = p->x + (Y - p->y) * (q->x - p->x) / (q->y - p->y); if (x < l) l = x; if (x > r) r = x;
        }
        int xa = up(l - .5f), xb = up(r - .5f); if (xa < 0) xa = 0; if (xb > W) xb = W; int n = xb - xa; if (n <= 0) continue;
        float dx = xa + .5f - a->x, dy = Y - a->y, z = a->z + zx * dx + zy * dy, s = a->s + .5f + sx * dx + sy * dy, u = 0, v = 0;
        float se = s + sx * (n - 1); if (s < 0) s = 0; if (s > 32.9f) s = 32.9f; int sd = se < 0 || se > 32.99f ? 0 : su;
        if (z < 0) z = 0; float ze = z + zx * (n - 1); if (ze < 0 || ze > 65535) zx = 0;
        if (tex) {
            u = a->u + ux * dx + uy * dy; v = a->v + vx * dx + vy * dy;
            float ue = u + ux * (n - 1), ve = v + vx * (n - 1); u = fminf(fmaxf(u, ulo), uhi); v = fminf(fmaxf(v, vlo), vhi); ue = fminf(fmaxf(ue, ulo), uhi); ve = fminf(fmaxf(ve, vlo), vhi);
            int m = n > 1 ? n - 1 : 1; span(cb + (y - y0) * W + xa, zb + (y - y0) * W + xa, n, z, zx, u * 4096, v * 4096, s * 65536, (int)((ue - u) * 4096) / m, (int)((ve - v) * 4096) / m, sd, J.tex, J.tw, sh, 0);
        } else span(cb + (y - y0) * W + xa, zb + (y - y0) * W + xa, n, z, zx, 0, 0, s * 65536, 0, 0, sd, NULL, 0, 0, col);
    }
}
static void IRAM_ATTR sort_faces(int part)
{
    int all = nf + ndf, n = 0, H = J.H, W = J.W; node_t *N = bins + part * NODES; uint16_t *hd = head[part];
    for (int i = 0; i < NBAND; i++) hd[i] = 0xFFFF;
    int a_ = part ? all / 2 : 0, b_ = part ? all : all / 2;
    for (int i = b_ - 1; i >= a_; i--) {                      // backwards, because the lists come out in reverse
        const out_t *a, *b, *c;
        if (i < nf) { const uint16_t *x = IX + i * 3; a = &O[x[0]]; b = &O[x[1]]; c = &O[x[2]]; if ((b->x - a->x) * (c->y - a->y) >= (c->x - a->x) * (b->y - a->y)) continue; }
        else { const face_t *f = &df[i - nf]; a = &O[nv + f->a]; b = &O[nv + f->b]; c = &O[nv + f->c]; }
        if (a->z == 0 || b->z == 0 || c->z == 0) continue;
        float lo = a->y < b->y ? a->y : b->y, hi = a->y > b->y ? a->y : b->y; if (c->y < lo) lo = c->y; if (c->y > hi) hi = c->y; if (hi < 0 || lo > H) continue;
        if ((a->x < 0 && b->x < 0 && c->x < 0) || (a->x > W && b->x > W && c->x > W)) continue;
        int ya = up(lo - .5f), yb = up(hi - .5f); if (ya < 0) ya = 0; if (yb > H) yb = H; if (ya >= yb) continue;             // falls between two rows
        for (int k = ya / ROWS; k <= (yb - 1) / ROWS && n < NODES; k++) { N[n] = (node_t){ i, hd[k] }; hd[k] = n++; }
    }
}
static uint16_t mix(uint16_t a, uint16_t b, int k)          // k: 0..32 of b
{
    uint32_t p = (a | (uint32_t)a << 16) & 0x07E0F81F, q = (b | (uint32_t)b << 16) & 0x07E0F81F, r = ((p * (32 - k) + q * k) >> 5) & 0x07E0F81F; return r | r >> 16;
}
static void corners(const r3_t *s, int part);
static void IRAM_ATTR picture(int part)
{
    const r3_t *s = J.s; int w = s->w, W = J.W, k; uint16_t bk = s->back;
    while ((k = __atomic_fetch_add(&turn_, 1, __ATOMIC_RELAXED)) < nband) {
        int y0 = k * ROWS, y1 = y0 + ROWS; if (y1 > J.H) y1 = J.H;
        int n = (y1 - y0) * W; uint16_t *zb = strip[part], *cb = s->fine ? strip[part] + W * ROWS : J.out + y0 * w;
        memset(zb, 0, n * 2); for (int i = 0; i < n; i++) cb[i] = bk;
        for (int h = 1; h >= 0; h--) for (int i = head[h][k]; i != 0xFFFF; ) {                                            // the added parts come first: they hide the most
            node_t q = bins[h * NODES + i]; int f = q.face; i = q.next;
            if (f >= nf) { const face_t *d = &df[f - nf]; face(&O[nv + d->a], &O[nv + d->b], &O[nv + d->c], d->col, false, cb, zb, y0, y1); }
            else { const uint16_t *x = IX + f * 3; face(&O[x[0]], &O[x[1]], &O[x[2]], 0, true, cb, zb, y0, y1); }
        }
        if (s->fine) for (int i = 0; i < (y1 - y0) / 2; i++) {
            const uint16_t *p = cb + i * 2 * W, *q = p + W; uint16_t *o = J.out + (y0 / 2 + i) * w;
            for (int x = 0; x < w; x++, p += 2, q += 2) {
                #define E(v) ((v | (uint32_t)v << 16) & 0x07E0F81F)
                uint32_t c = E(p[0]) + E(p[1]) + E(q[0]) + E(q[1]) + 0x00401002; c = c >> 2 & 0x07E0F81F; o[x] = c | c >> 16;
            }
        }
    }
}
static void corners(const r3_t *s, int part)
{
    int w = s->w, h = s->h;
    int R = s->round; int ys = part ? h - R : 0;                 // corners
    for (int i = 0; i < R; i++) {
        int y = ys + i; float dy = part ? i + .5f : R - i - .5f;
        for (int x = 0; x < R; x++) {
            float dx = R - x - .5f, e = R - sqrtf(dx * dx + dy * dy) + .5f; if (e >= 1) break;
            int k = e <= 0 ? 32 : (int)((1 - e) * 32); uint16_t *l = J.out + y * w + x, *r = J.out + y * w + w - 1 - x; *l = mix(*l, s->page, k); *r = mix(*r, s->page, k);
        }
    }
}
void r3_draw(const r3_t *s, uint16_t *out, void (*both)(void (*)(int)))
{
    if (!ok) return;
    things(s);
    float near = s->dist - 78, far = s->dist + 78; if (near < 12) near = 12; J.z0 = 1 / far; J.zk = 65000 / (1 / near - 1 / far);
    J.s = s; J.out = out; J.c = cam_of(s); J.k = s->fine ? 2 : 1; J.W = s->w * J.k; J.H = s->h * J.k; nband = (J.H + ROWS - 1) / ROWS; if (nband > NBAND) return; turn_ = 0;
    float px = J.c.f * J.k / s->dist; bool big = px > AT / 110.5f * .75f; J.tex = big ? skin : skin2; J.tw = big ? AT : AT / 2; J.sh = big ? 15 : 16;
    both(points); both(sort_faces); both(picture); corners(s, 0); corners(s, 1);
}
