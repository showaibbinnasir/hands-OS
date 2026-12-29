#include "video.h"
#include "../media/media.h"
#include "../plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FIFO (3u << 20)                    // pictures and sound read ahead, about a second: a slow moment of the card goes unnoticed
#define AHEAD_MS 900
#define RN 131072                          // sound, one channel
#define LAG_MS 45                          // what the speaker still has in its own buffer
#define OUT_W 800
#define OUT_H 480
#define OUT_SIZE (OUT_W * OUT_H * 2)
static vp_t S; static char path_[200]; static uint32_t from_; static volatile uint32_t job, seek_n, seek_ms; static volatile bool want_play, made, shut_;
#define LOCKED(...) do { plat_vp_lock(); __VA_ARGS__; plat_vp_unlock(); } while (0)
/* sound */
static int16_t *ring; static volatile uint32_t rh, rt; static volatile int s_hz; static uint32_t s_frac; static volatile bool s_go;       // rh: written, rt: played
/* time: sound leads as long as there is some, the clock takes over where there is none */
static uint32_t t_base, t_since; static uint32_t s_base, s_rt; static bool t_run;
static uint32_t now_ms(void) { return t_base + (t_run ? plat_ticks() - t_since : 0); }
static void clock_set(uint32_t ms, bool run) { t_base = ms; t_since = plat_ticks(); t_run = run; }
/* pictures for the screen: one shown, one ready, one in the making */
static uint16_t *pix[3]; static int shown = -1, ready = -1; static uint32_t rev_; static int out_w, out_h, stride_[3];
static int spare(void) { for (int i = 0; i < 3; i++) if (i != shown && i != ready) return i; return 0; }
const uint16_t *vp_take(int *w, int *h, int *st, uint32_t *rev)
{
    LOCKED(if (ready >= 0) { shown = ready; ready = -1; rev_++; } *w = out_w; *h = out_h; *st = shown >= 0 ? stride_[shown] : 0; *rev = rev_);
    return shown >= 0 ? pix[shown] : NULL;
}
bool vp_snd_on(void) { return s_go; }
void vp_snd_mix(int16_t *o, int n, int hz)
{
    if (!s_go || !s_hz || !ring) return;
    uint32_t step = ((uint64_t)s_hz << 16) / hz, a = rt, h = rh;
    for (int i = 0; i < n; i++, o += 2) {
        if (h - a < 2) break;                                                             // nothing there yet: the picture waits too
        int f = s_frac >> 1, v = (ring[a & (RN - 1)] * (32768 - f) + ring[(a + 1) & (RN - 1)] * f) >> 15;
        for (int c = 0; c < 2; c++) { int x = o[c] + v; o[c] = x > 32767 ? 32767 : x < -32768 ? -32768 : x; }
        s_frac += step; a += s_frac >> 16; s_frac &= 65535;
    }
    __sync_synchronize(); rt = a;
}
static void hear(const uint8_t *b, size_t n, const avi_info_t *v)
{
    int f = v->ch * v->bits / 8; size_t m = n / f; uint32_t h = rh; if (m > RN - (rh - rt)) m = RN - (rh - rt);
    for (size_t i = 0; i < m; i++, b += f) { int a = v->bits == 16 ? (int16_t)(b[0] | b[1] << 8) : (b[0] - 128) << 8; if (v->ch > 1) a = (a + (v->bits == 16 ? (int16_t)(b[2] | b[3] << 8) : (b[1] - 128) << 8)) / 2; ring[(h + i) & (RN - 1)] = a; }
    __sync_synchronize(); rh = h + m;
}
/* the pictures that were read ahead */
typedef struct { uint32_t at, n, frame; } pic_t;
#define PICS 128
static uint8_t *ff; static uint32_t fh, ft; static pic_t pq[PICS]; static uint32_t ph, pt;
static uint8_t *room_for(uint32_t n)                      // a piece in one go, or NULL
{
    n = (n + 63) & ~63u; if (ph - pt >= PICS || n > FIFO) return NULL;
    if (ph == pt) { fh = ft = 0; return ff; }
    if (fh >= ft) { if (FIFO - fh >= n) return ff + fh; if (ft > n) { fh = 0; return ff; } return NULL; }
    return ft - fh > n ? ff + fh : NULL;
}
static void err(const char *e) { LOCKED(snprintf(S.err, sizeof S.err, "%s", e); S.on = S.playing = S.waiting = false; want_play = false); s_go = false; }
static void show(uint32_t me)
{
    static char path[200]; uint32_t from, seen; avi_info_t v; const char *why;
    LOCKED(strcpy(path, path_); from = from_; seen = seek_n);
    avi_t *a = avi_open(path, &v, &why); if (!a) { if (job == me) err(why); return; }
    bool ok = plat_vp_begin(); for (int i = 0; i < 3; i++) if (!pix[i]) ok = (pix[i] = plat_vp_buf(OUT_SIZE)) && ok;
    if (!ring) ring = BIG_ALLOC(RN * 2);
    if (!ff) ff = BIG_ALLOC(FIFO);
    if (!ok || !ring || !ff) { avi_close(a); plat_vp_end(); err("There isn't enough memory right now. Close other apps or restart the board."); return; }
    rt = rh = 0; s_frac = 0; s_hz = v.hz; LOCKED(shown = ready = -1; out_w = v.w; out_h = v.h; S.w = v.w; S.h = v.h; S.dur = v.ms);
    bool fresh = true, over = false, first = true, held = false, started = false; int made_ = -1, bad = 0, late = 0; uint32_t made_at = 0, target = from; uint8_t *keep = NULL; size_t keep_n = 0; uint32_t keep_f = 0; int kind = -1;
    while (job == me) {
        if (seek_n != seen) { LOCKED(seen = seek_n; target = seek_ms); fresh = true; }
        if (fresh) {                                                                      // begin at another place
            fresh = false; s_go = started = false; plat_vp_sleep(2); uint32_t f = (uint64_t)target * 1000 / v.us; if (v.frames && f >= v.frames) f = v.frames - 1;
            avi_seek(a, f); rt = rh; s_frac = 0; ph = pt = fh = ft = 0; made_ = -1; over = held = false; first = true; kind = -1; late = 0; clock_set((uint64_t)avi_at(a) * v.us / 1000, false); s_base = t_base; s_rt = rt;
            LOCKED(S.ended = false; S.waiting = want_play);
        }
        /* read ahead */
        for (int k = 0; k < 6 && !over; k++) {
            if (!held) { kind = avi_next(a, &keep, &keep_n); keep_f = avi_at(a) - 1; held = kind != AVI_END; if (kind == AVI_END) { over = true; break; } }
            if (kind == AVI_SND) { if (RN - (rh - rt) < keep_n / (v.ch * v.bits / 8)) break; if (v.hz) hear(keep, keep_n, &v); held = false; }
            else {
                if (ph != pt && (uint64_t)(keep_f - pq[pt % PICS].frame) * v.us > AHEAD_MS * 1000) break;
                uint8_t *q = room_for(keep_n); if (!q) break;
                if (keep_n) memcpy(q, keep, keep_n);
                pq[ph % PICS] = (pic_t){ q - ff, keep_n, keep_f }; ph++; fh = q - ff + ((keep_n + 63) & ~63u); held = false;
            }
        }
        if (job != me) break;
        /* time */
        bool play = want_play, snd = v.hz && (rh - rt > 1 || (!over && started)), full = over || (ph != pt && (uint64_t)(pq[(ph - 1) % PICS].frame - pq[pt % PICS].frame) * v.us > 400000) || held;
        if (play && !started && (full || ph - pt >= PICS - 1)) { started = true; s_rt = rt; s_base = now_ms(); clock_set(s_base, true); s_go = v.hz && rh - rt > 1; LOCKED(S.waiting = false); }
        if (!play && started) { uint32_t p = now_ms(); started = false; s_go = false; clock_set(p, false); }
        if (started && snd && s_go) { uint32_t p = s_base + (uint64_t)(rt - s_rt) * 1000 / v.hz; p = p > LAG_MS + s_base ? p - LAG_MS : s_base; uint32_t c = now_ms(); if (rh - rt < 2 || !t_run || p > c + 60 || c > p + 60) clock_set(p, rh - rt > 1); else if (p != c) { t_base += p > c ? 1 : -1; } }          // sound moves in small steps, the clock smoothly
        else if (started && !t_run && !(v.hz && !over)) clock_set(now_ms(), true);
        if (started && v.hz && !s_go && rh - rt > 1) { s_rt = rt; s_base = now_ms(); s_go = true; }
        /* pictures */
        uint32_t t = now_ms();
        if (made_ < 0 && pt != ph) {
            pic_t *p = &pq[pt % PICS]; uint32_t due = (uint64_t)p->frame * v.us / 1000; bool skip = !first && started && due + 70 < t && ++late < 8;      // behind: leave some out, never many in a row
            if (!skip && p->n) {
                late = 0; int k; LOCKED(k = spare()); int st = v.w; if (plat_vp_jpeg(ff + p->at, p->n, pix[k], OUT_SIZE, v.w, v.h, &st)) { made_ = k; made_at = due; stride_[k] = st; bad = 0; }
                else if (++bad > 20) { err("This video is damaged, or its pictures are of a kind the board can't unpack."); break; }
            }
            ft = p->at + ((p->n + 63) & ~63u); pt++;
        }
        if (made_ >= 0 && (first || made_at <= t)) { LOCKED(ready = made_); made_ = -1; first = false; }
        LOCKED(S.pos = t; S.playing = play);
        if (over && pt == ph && made_ < 0 && rh - rt < 600 && t + 30 >= (uint64_t)avi_at(a) * v.us / 1000 && !S.ended) { s_go = false; LOCKED(S.ended = true; S.pos = S.dur); want_play = false; started = false; clock_set(t, false); }
        int nap = made_ >= 0 && started ? (int)(made_at - t) : !play || over ? 10 : 2; plat_vp_sleep(nap < 1 ? 1 : nap > 10 ? 10 : nap);
    }
    s_go = false; avi_close(a); plat_vp_end();
}
static void run(void)
{
    uint32_t done = 0;
    for (;;) {
        uint32_t me = job; if (me == done) { plat_vp_sleep(30); continue; }
        done = me; bool on; LOCKED(on = S.on);
        if (on) show(me);
        LOCKED(if (job == me && shut_) { shown = ready = -1; for (int i = 0; i < 3; i++) if (pix[i]) { BIG_FREE(pix[i]); pix[i] = NULL; } if (ff) { BIG_FREE(ff); ff = NULL; } });
    }
}
void vp_open(const char *p, uint32_t ms)
{
    if (!made) made = plat_vp_task(run);
    LOCKED(snprintf(path_, sizeof path_, "%s", p); from_ = ms; memset(&S, 0, sizeof S); S.on = S.waiting = S.playing = true; S.pos = ms; want_play = true; shut_ = false; job++);
    if (!made) err("There isn't enough memory right now. Restart the board and try again.");
}
void vp_close(void) { if (!made) return; s_go = false; LOCKED(S.on = S.playing = false; want_play = false; shown = -1; shut_ = true; job++); }
void vp_lost(const char *e) { if (!made || !S.on) return; s_go = false; LOCKED(snprintf(S.err, sizeof S.err, "%s", e); S.on = S.waiting = false; want_play = false; job++); }        // the last picture stays until the page is closed
void vp_get(vp_t *o) { if (!made) { memset(o, 0, sizeof *o); return; } LOCKED(*o = S); o->playing = want_play; }
void vp_play(bool on) { if (S.ended && on) vp_seek(0); want_play = on; }
void vp_seek(uint32_t ms) { LOCKED(seek_ms = ms; seek_n++; S.pos = ms; S.ended = false); }
bool vp_on_card(const char *root) { bool r; LOCKED(r = !strncmp(path_, root, strlen(root))); return r; }
