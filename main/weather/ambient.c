// Weather sounds, made up on the spot so nothing has to be stored: rain, thunder, wind, crickets, birds and a quiet, slow piece of music that follows the mood.
#include "wx.h"
#include "../media/media.h"
#include <math.h>
#include <string.h>
static amb_t want; static volatile bool on; static volatile uint32_t boom_n; static volatile float boom_near;
static float lev;                                      // everything fades together
static float tab[513];
static uint32_t rs = 0x9E3779B9;
static inline float nz(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (int32_t)rs * (1.f / 2147483648.f); }
static float u01(void) { return nz() * .5f + .5f; }
static inline float sn(float p) { p *= 512; int i = (int)p; float f = p - i; i &= 511; return tab[i] + (tab[i + 1] - tab[i]) * f; }
void amb_set(const amb_t *a) { if (a) want = *a; on = a != NULL; }
void amb_thunder(float n) { boom_near = n; boom_n++; }
bool amb_on(void) { return on || lev > .001f; }

typedef struct { float p, f, a, d, df; } ping_t;       // a decaying tone that may glide: raindrops, birds, bells
static ping_t dp[6], bell[5];
static amb_t L;
static const float SC[4][8] = {                        // notes that always fit together, one set per mood: bright, night, rain, storm
    { 261.6f, 293.7f, 329.6f, 392.0f, 440.0f, 523.3f, 587.3f, 659.3f }, { 220.0f, 261.6f, 293.7f, 329.6f, 392.0f, 440.0f, 523.3f, 587.3f },
    { 196.0f, 233.1f, 261.6f, 293.7f, 349.2f, 392.0f, 466.2f, 523.3f }, { 146.8f, 174.6f, 196.0f, 220.0f, 261.6f, 293.7f, 349.2f, 392.0f } };
static const uint8_t CH[4][3] = { { 0, 2, 3 }, { 1, 3, 4 }, { 0, 3, 5 }, { 2, 4, 6 } };

void amb_mix(int16_t *out, int n, int hz, bool under)
{
    static float b1, b2, r1, r2, w1, w2, gust, gp, tl, tl2, tv, tc, cr_t, bd_t = 2, bl_t = 1, ch_t, sw, pv[3], pf[3], pa[3], echo_l; static int cr_k, chord, mood = -1; static uint32_t bn; static float t_wait = -1, t_near; static int bd_n; static float bd_f;
    static float *eb; static int ei;
    if (!eb && !(eb = BIG_ALLOC(4096 * sizeof *eb))) return;
    if (!tab[1]) for (int i = 0; i < 513; i++) tab[i] = sinf(i * 6.2831853f / 512);
    float dt = n / (float)hz, ih = 1.f / hz, e = 1 - expf(-dt * 1.4f);
    float target = !on ? 0 : under ? .30f : 1, l0 = lev; lev += (target - lev) * (1 - expf(-dt * (on ? 2.2f : 5.f))); if (!on && lev < .002f) lev = 0;
    #define EZ(x) L.x += (want.x - L.x) * e
    EZ(rain); EZ(wind); EZ(night); EZ(birds); EZ(snow); EZ(music);
    if (bn != boom_n) { bn = boom_n; t_near = boom_near; t_wait = .15f + (1 - t_near) * 1.6f; }        // light arrives first
    if (t_wait >= 0 && (t_wait -= dt) < 0) { tv = .55f + .45f * t_near; tc = t_near > .45f ? 1 : .25f; }
    gp += dt; gust = .55f + .45f * sinf(gp * .43f) * sinf(gp * .19f + 1) + .12f * sinf(gp * 1.3f);
    float wf = (.018f + .035f * gust) * 44100 * ih, wq = .10f, wa = L.wind * gust * gust * .55f;
    if ((bl_t -= dt) < 0) {                              // a soft bell now and then
        bl_t = 1.1f + u01() * 2.6f; int k = want.mood & 3; ping_t *q = &bell[(int)(u01() * 4.99f)];
        *q = (ping_t){ 0, SC[k][(int)(u01() * 7.99f)] * (u01() < .4f ? 2 : 1) * ih, .10f * (.6f + .4f * u01()), expf(-ih / (1.3f + u01())), 0 };
    }
    if ((ch_t -= dt) < 0 || mood != want.mood) { mood = want.mood; ch_t = 9; chord = (chord + 1) & 3; }
    for (int k = 0; k < 3; k++) {                        // the chord underneath: voices dip, change note, come back
        float f = SC[mood & 3][CH[chord][k]] * .5f * ih; bool other = fabsf(f - pf[k]) > 1e-7f;
        if (other && pa[k] < .02f) pf[k] = f;
        pa[k] += ((other ? 0 : 1) - pa[k]) * (1 - expf(-dt * (other ? 2.2f : .7f)));
    }
    if ((bd_t -= dt) < 0) { if (!bd_n) { bd_n = 2 + u01() * 5; bd_f = 2300 + u01() * 1900; } if (--bd_n) bd_t = .09f + u01() * .09f; else bd_t = 1.4f + u01() * 4; if (L.birds > .05f) dp[5] = (ping_t){ 0, bd_f * (1 + nz() * .12f) * ih, .10f * L.birds, expf(-ih / .035f), nz() * 9000 * ih * ih }; }
    for (int i = 0; i < n; i++) {
        float w = nz(), s = 0;
        // rain: a wide soft hiss with the low rumble of a roof, and single drops
        b1 += (w - b1) * .42f; b2 += (b1 - b2) * .05f; r1 += (w - r1) * .012f; r2 += (r1 - r2) * .05f;
        s += L.rain * ((b1 - b2) * .20f + r2 * 1.6f) + L.snow * (b2 - r1) * .05f;
        // wind: noise through a moving whistle
        w1 += wf * w2; float hp = w - w1 - wq * w2; w2 += wf * hp; s += w2 * wa * .11f;
        // thunder: a crack, then a long roll that gets darker
        if (tv > .0005f) { tl += (w - tl) * (.012f + .10f * tc); tl2 += (tl - tl2) * (.03f + .3f * tc); s += tv * tl2 * (6.5f - 3.2f * tc) * (.72f + .28f * sn(sw)); sw += (1.7f + tc * 6) * ih; if (sw > 1) sw -= 1; tv *= 1 - .62f * ih; tc *= 1 - 5.5f * ih; }
        float m = 0;
        if (L.music > .01f) {
            for (int k = 0; k < 3; k++) { pv[k] += pf[k]; if (pv[k] > 2) pv[k] -= 2; m += pa[k] * (sn(pv[k]) + .35f * sn(pv[k] * 2 + .1f)) * .040f; }
            for (int k = 0; k < 5; k++) if (bell[k].a > .0004f) { ping_t *q = &bell[k]; q->p += q->f; if (q->p > 8) q->p -= 8; m += q->a * (sn(q->p) + .22f * sn(q->p * 3) * q->a * 10); q->a *= q->d; }
            float ec = eb[ei]; echo_l += (ec - echo_l) * .35f; eb[ei] = m + echo_l * .46f; ei = (ei + 1) & 4095; m = (m + echo_l * .5f) * L.music;
        }
        for (int k = 0; k < 6; k++) if (dp[k].a > .0004f) { ping_t *q = &dp[k]; q->p += q->f; if (q->p > 1) q->p -= 1; q->f += q->df; if (q->f < 0) q->f = 0; m += q->a * sn(q->p); q->a *= q->d; }
        if (L.rain > .05f && (rs & 0x3FFF) < 9 * L.rain) { ping_t *q = &dp[(rs >> 16) % 5]; if (q->a < .003f) *q = (ping_t){ 0, (900 + u01() * 2600) * ih, (.02f + .05f * u01() * u01()) * L.rain, expf(-ih / (.004f + .012f * u01())), 0 }; }
        // crickets: short trills of a very high note
        if (L.night > .02f) { cr_t += ih; if (cr_t > .034f) { cr_t -= .034f; if (++cr_k > 26) cr_k = 0; } if (cr_k < 9 || (cr_k > 13 && cr_k < 18)) { static float cp; cp += 4350 * ih; if (cp > 1) cp -= 1; float a = cr_t < .022f ? sn(cr_t * 22.7f) : 0; s += sn(cp) * a * .016f * L.night; } }
        float g = l0 + (lev - l0) * i / n, v = (s + m) * g * 26000 + out[i * 2];
        int q = v > 30000 ? 30000 + (v - 30000) * .1f : v < -30000 ? -30000 + (v + 30000) * .1f : v; if (q > 32767) q = 32767; if (q < -32768) q = -32768;
        out[i * 2] = out[i * 2 + 1] = q;
    }
}
