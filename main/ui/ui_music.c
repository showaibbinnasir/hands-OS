// Music: the player with its sound halo and liquid progress line, the song list, and the card inside the pull-down panel.
#include "ui.h"
#include "../music.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static music_t M;
static const cover_t *cov;                 // on screen now
static lv_image_dsc_t D[2][3];             // [current / incoming][back, round, thumb]
static int di;
static bool fading;
static uint32_t c1 = 0x7FB0FF, c2 = 0xC58BFF, c3 = 0x6FE3E1;
static float energy, phase; static uint8_t bands[BANDS];
#define WHITE2 0xC9D1E0

static void clock_ms(char *b, size_t n, uint32_t ms) { unsigned s = ms / 1000; if (s >= 3600) snprintf(b, n, "%u:%02u:%02u", s / 3600, s / 60 % 60, s % 60); else snprintf(b, n, "%u:%02u", s / 60, s % 60); }
static void set_text(lv_obj_t *l, const char *s) { if (strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }
static void img_dsc(lv_image_dsc_t *d, lv_color_format_t cf, int w, int h, int bpp, const void *px)
{
    *d = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = cf, .w = w, .h = h, .stride = w * bpp }, .data_size = w * h * bpp, .data = px };
}
static uint32_t over(uint32_t d, uint32_t c, int a)        // colour c with strength a on top of d (ARGB)
{
    if (a <= 0) return d;
    int da = d >> 24, oa = a + da * (255 - a) / 255, r = 0;
    for (int s = 16; s >= 0; s -= 8) { int x = ((int)(c >> s & 255) * a + (int)(d >> s & 255) * da / 255 * (255 - a)) / oa; r |= (x > 255 ? 255 : x) << s; }
    return (uint32_t)oa << 24 | r;
}

/* ===================================================== liquid progress line */
typedef struct { lv_obj_t *o, *now, *end; lv_image_dsc_t d; uint32_t *px; int w, h; float drag, shown; bool still; } wave_t;
static wave_t W1, W2;                      // player, panel card
#define KN 26                              // room for the knob and its glow
static void wave_draw(wave_t *w, bool moving)
{
    float f = w->drag >= 0 ? w->drag : M.dur ? (float)M.pos / M.dur : 0;
    if (f > 1) f = 1;
    if (!moving && w->still && fabsf(f - w->shown) < .0005f) return;
    w->shown = f; w->still = !moving;
    int by = w->h - KN - 2, x0 = KN, x1 = w->w - KN;
    float kx = x0 + (x1 - x0) * f, len = kx - x0, amp = (by - 3) * (.16f + .84f * energy) * (len < 130 ? len / 130 : 1);
    uint32_t col[3] = { c3, c2, c1 };
    static const float A[3] = { .82f, 1.f, .66f }, K[3] = { .019f, .027f, .038f }, V[3] = { 1.f, -1.35f, 1.8f }, P[3] = { 0, 2.1f, 4.f };
    memset(w->px, 0, w->w * w->h * 4);
    for (int x = x0; x < kx && len > 4; x++) {
        float u = (x - x0) / len, env = sinf(3.14159f * u), t[3], top = by;
        for (int i = 0; i < 3; i++) { float h = amp * A[i] * env * (.52f + .48f * sinf(x * K[i] + phase * V[i] + P[i])); t[i] = by - h; if (t[i] < top) top = t[i]; }
        for (int y = (int)top; y < by; y++) {
            uint32_t p = 0;
            for (int i = 0; i < 3; i++) { float c = y + 1 - t[i]; if (c > 0) p = over(p, col[i], (c < 1 ? c : 1) * (i == 2 ? 235 : 185)); }
            w->px[y * w->w + x] = p;
        }
    }
    for (int x = x0 - 2; x < x1 + 2; x++) for (int y = by - 2; y < by + 2; y++) {
        uint32_t *p = &w->px[y * w->w + x]; int a = (x < x0 || x >= x1) && (y == by - 2 || y == by + 1) ? 0 : 255;
        *p = over(*p, 0xFFFFFF, x < kx ? a : a * 68 / 255);
    }
    float R = w->drag >= 0 ? 13.5f : 11.f;
    for (int y = by - KN + 1; y < by + KN && y < w->h; y++) for (int x = (int)kx - KN; x <= (int)kx + KN; x++) {
        if (x < 0 || x >= w->w || y < 0) continue;
        float dx = x + .5f - kx, dy = y + .5f - by, r = sqrtf(dx * dx + dy * dy);
        if (r > KN) continue;
        uint32_t *p = &w->px[y * w->w + x];
        float g = 1 - r / KN; *p = over(*p, c1, g * g * 230);
        float o = R - r + .5f, in = R - 3.2f - r + .5f;
        if (o > 0) *p = over(*p, 0xFFFFFF, (o < 1 ? o : 1) * 255);
        if (in > 0) *p = over(*p, c1, (in < 1 ? in : 1) * 255);
    }
    lv_obj_invalidate(w->o);
    char b[16];
    clock_ms(b, sizeof b, w->drag >= 0 ? (uint32_t)(M.dur * w->drag) : M.pos); set_text(w->now, b);
    clock_ms(b, sizeof b, M.dur); set_text(w->end, b);
}
static void wave_touch(lv_event_t *e)
{
    wave_t *w = lv_event_get_user_data(e);
    lv_event_code_t c = lv_event_get_code(e);
    if (c == LV_EVENT_DELETE) { w->o = NULL; return; }
    if (c == LV_EVENT_PRESSED || c == LV_EVENT_PRESSING) {
        lv_point_t p; lv_area_t a; lv_indev_get_point(lv_indev_active(), &p); lv_obj_get_coords(w->o, &a);
        w->drag = LV_CLAMP(0.f, (float)(p.x - a.x1 - KN) / (w->w - 2 * KN), 1.f); w->still = false;
        return;
    }
    if (w->drag >= 0 && c == LV_EVENT_RELEASED) { M.pos = M.dur * w->drag; plat_music_seek(M.pos); }
    w->drag = -1; w->still = false;
}
static void wave_make(wave_t *w, lv_obj_t *p, int x, int y, int wd, int h)
{
    if (!w->px) { w->px = BIG_ALLOC(wd * h * 4); w->w = wd; w->h = h; img_dsc(&w->d, LV_COLOR_FORMAT_ARGB8888, wd, h, 4, w->px); }
    w->drag = -1; w->still = false;
    w->o = lv_image_create(p);
    lv_obj_set_pos(w->o, x, y);
    if (w->px) lv_image_set_src(w->o, &w->d);
    lv_obj_add_flag(w->o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(w->o, LV_OBJ_FLAG_SCROLL_CHAIN | LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_event_code_t ev[] = { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST, LV_EVENT_DELETE };
    for (int i = 0; i < 5; i++) lv_obj_add_event_cb(w->o, wave_touch, ev[i], w);
    w->now = txt(p, "0:00", fnt(F_CAP, false), WHITE2); w->end = txt(p, "0:00", fnt(F_CAP, false), WHITE2);
    lv_obj_set_pos(w->now, x + KN - 2, y + h - KN + 14);
    lv_obj_align(w->end, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_width(w->end, 80); lv_obj_set_style_text_align(w->end, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_align(w->end, LV_ALIGN_TOP_LEFT); lv_obj_set_pos(w->end, x + wd - KN + 2 - 80, y + h - KN + 14);
}

/* =============================================================== sound halo */
#define HD 312
#define NB 72
#define HR 126.f
typedef struct { uint32_t at; uint8_t bar, cov, rad; } hp_t;
static hp_t *hp; static int hn; static uint8_t *hpx; static lv_image_dsc_t hd; static lv_obj_t *halo, *halo2;     // player, home
static float hl[NB]; static bool h_still, pl_front;
static void halo_init(void)
{
    if (hp) return;
    hpx = BIG_ALLOC(HD * HD); hp = BIG_ALLOC(sizeof(hp_t) * 24000);
    if (!hpx || !hp) return;
    img_dsc(&hd, LV_COLOR_FORMAT_A8, HD, HD, 1, hpx);
    for (int y = 0; y < HD; y++) for (int x = 0; x < HD; x++) {
        float dx = x + .5f - HD / 2, dy = y + .5f - HD / 2, r = sqrtf(dx * dx + dy * dy);
        if (r < HR - 1 || r > HR + 29) continue;
        float a = atan2f(dx, -dy) / 6.2831853f * NB + NB; int b = (int)a;
        float off = fabsf(a - b - .5f) * 6.2831853f / NB * r, c = 2.3f - off + .5f;
        if (c <= 0 || hn >= 24000) continue;
        hp[hn++] = (hp_t){ y * HD + x, b % NB, (c > 1 ? 1 : c) * 255, LV_CLAMP(0, (int)((r - HR) * 4 + 4), 255) };
    }
}
static void halo_draw(void)
{
    float mv = 0, avg = 0;
    for (int i = 0; i < BANDS; i++) avg += bands[i] / 255.f / BANDS;
    for (int b = 0; b < NB; b++) {
        int k = b < NB / 2 ? b : NB - 1 - b;                       // mirrored left and right, bass at the bottom
        float q = (NB / 2 - 1 - k) * (BANDS - 1.f) / (NB / 2 - 1); int i = (int)q; float f = q - i;
        float v = M.playing ? (bands[i] * (1 - f) + bands[i < BANDS - 1 ? i + 1 : i] * f) / 255.f : 0;
        v = LV_CLAMP(0.f, (v - .62f * avg) * 1.75f, 1.f);              // loud songs would otherwise hold every bar at the top
        float t = 3 + 25 * v;
        float d = (t - hl[b]) * (t > hl[b] ? .62f : .2f);
        hl[b] += d; mv += fabsf(d);
    }
    if (mv < .4f && h_still) return;
    h_still = mv < .4f;
    int l4[NB]; for (int b = 0; b < NB; b++) l4[b] = hl[b] * 4 + 4;
    for (int i = 0; i < hn; i++) { int k = l4[hp[i].bar] - hp[i].rad; hpx[hp[i].at] = k <= 0 ? 0 : k >= 4 ? hp[i].cov : hp[i].cov * k >> 2; }
    if (pl_front) lv_obj_invalidate(halo); else if (halo2) lv_obj_invalidate(halo2);
}

/* =================================================================== player */
static lv_obj_t *pl, *bk[2], *rd[2], *l_src, *l_title, *l_art, *b_play, *b_shuf, *b_rep, *l_vol, *s_vol;
static lv_obj_t *card, *k_th[2], *k_title, *k_art, *k_play;
static lv_obj_t *hero, *hc[2], *h_play;
static bool pl_empty;
static void a_iopa(void *o, int32_t v) { lv_obj_set_style_image_opa(o, v, 0); }

static void do_toggle(lv_event_t *e) { (void)e; plat_music_toggle(); }
static void do_next(lv_event_t *e) { (void)e; plat_music_next(); }
static void do_prev(lv_event_t *e) { (void)e; plat_music_prev(); }
static void modes(void)
{
    if (!pl || pl_empty) return;
    lv_obj_t *s = lv_obj_get_child(b_shuf, 0), *r = lv_obj_get_child(b_rep, 0);
    lv_obj_set_style_text_color(s, COL(cfg.shuffle ? c1 : 0x98A2B8), 0);
    lv_obj_set_style_text_color(r, COL(cfg.repeat ? c1 : 0x98A2B8), 0);
    lv_label_set_text(r, cfg.repeat == REPEAT_ONE ? IC_REPEAT_ONCE : IC_REPEAT);
}
static void do_shuf(lv_event_t *e) { (void)e; cfg.shuffle = !cfg.shuffle; plat_cfg_save(); modes(); toast(IC_SHUFFLE, c1, cfg.shuffle ? "Shuffle on" : "Shuffle off"); }
static void do_rep(lv_event_t *e)
{
    (void)e; cfg.repeat = (cfg.repeat + 1) % 3; plat_cfg_save(); modes();
    toast(cfg.repeat == REPEAT_ONE ? IC_REPEAT_ONCE : IC_REPEAT, c1, cfg.repeat == REPEAT_ONE ? "Repeating this song" : cfg.repeat ? "Repeating all songs" : "Repeat off");
}
static void vol_ic(void) { set_text(l_vol, !cfg.volume ? IC_SPEAKER_X : cfg.volume < 50 ? IC_SPEAKER_LOW : IC_SPEAKER_HIGH); }
static void do_vol(lv_event_t *e)
{
    cfg.volume = lv_slider_get_value(s_vol);
    plat_music_volume(cfg.volume);
    set_text(l_vol, !cfg.volume ? IC_SPEAKER_X : cfg.volume < 50 ? IC_SPEAKER_LOW : IC_SPEAKER_HIGH);
    if (lv_event_get_code(e) == LV_EVENT_RELEASED) plat_cfg_save();
}
static lv_obj_t *round_btn(lv_obj_t *p, int cx, int cy, int d, const char *ic, const lv_font_t *f, uint32_t fg, lv_event_cb_t cb)
{
    lv_obj_t *b = box(p, cx - d / 2, cy - d / 2, d, d);
    lv_obj_set_style_radius(b, d / 2, 0);
    lv_obj_set_style_bg_color(b, lv_color_white(), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(b, 50, LV_STATE_PRESSED);
    lv_obj_t *l = txt(b, ic, f, fg); lv_obj_center(l);
    tap(b, cb, NULL);
    return b;
}
static void play_icon(lv_obj_t *b) { set_text(lv_obj_get_child(b, 0), M.playing ? IC_PAUSE : IC_PLAY); }
static void a_both_x(void *v, int32_t x) { (void)v; for (int i = 0; i < 2; i++) lv_obj_set_style_translate_x(rd[i], x, 0); lv_obj_set_style_translate_x(halo, x, 0); }
static void swipe(lv_event_t *e)            // drag the cover sideways to change song
{
    static int x0, dx; lv_point_t p; lv_indev_get_point(lv_indev_active(), &p);
    lv_event_code_t c = lv_event_get_code(e);
    if (c == LV_EVENT_PRESSED) { x0 = p.x; dx = 0; lv_anim_delete(&hd, a_both_x); return; }
    if (c == LV_EVENT_PRESSING) { int d = (p.x - x0) * 2 / 3; d = LV_CLAMP(-70, d, 70); if (d != dx) { dx = d; a_both_x(NULL, d); } return; }
    if (c == LV_EVENT_RELEASED) { if (dx > 42) plat_music_prev(); else if (dx < -42) plat_music_next(); else if (LV_ABS(dx) < 6) plat_music_toggle(); }
    anim(&hd, a_both_x, dx, 0, 420, 0, NULL); dx = 0;
}
static void settle(void)                     // the incoming cover is now simply the cover
{
    if (!fading) return;
    fading = false;
    if (pl && !pl_empty) for (int i = 0; i < 2; i++) { lv_obj_t *n = i ? rd[1] : bk[1]; lv_anim_delete(n, NULL); lv_image_set_src(i ? rd[0] : bk[0], &D[di][i]); lv_obj_add_flag(n, LV_OBJ_FLAG_HIDDEN); }
    if (hero) { lv_anim_delete(hc[1], NULL); lv_image_set_src(hc[0], &D[di][1]); lv_obj_add_flag(hc[1], LV_OBJ_FLAG_HIDDEN); }
    if (card) { lv_anim_delete(k_th[1], NULL); lv_image_set_src(k_th[0], &D[di][2]); lv_obj_add_flag(k_th[1], LV_OBJ_FLAG_HIDDEN); }
    plat_music_cover_release();
}
static void faded(lv_anim_t *a) { (void)a; settle(); }
static void tint(void)
{
    if (pl && !pl_empty) {
        lv_obj_set_style_text_color(l_src, COL(c1), 0);
        lv_obj_set_style_image_recolor(halo, COL(c1), 0);
        lv_obj_set_style_bg_color(s_vol, COL(c1), LV_PART_INDICATOR);
        modes();
    }
    if (hero) lv_obj_set_style_image_recolor(halo2, COL(c1), 0);
    if (card) {
        lv_obj_set_style_bg_color(card, lv_color_mix(COL(c1), lv_color_hex(0x10131E), 112), 0);
        lv_obj_set_style_bg_grad_color(card, lv_color_mix(COL(c2), lv_color_hex(0x10131E), 62), 0);
    }
    W1.still = W2.still = h_still = false;
}
static void cover_new(void)
{
    static uint32_t have;
    if (fading) return;
    uint32_t rev; const cover_t *n = plat_music_cover_take(&rev);
    if (!n || rev == have) return;
    have = rev; di = !di; cov = n;
    img_dsc(&D[di][0], LV_COLOR_FORMAT_RGB565, SW, SH, 2, n->back);
    img_dsc(&D[di][1], LV_COLOR_FORMAT_ARGB8888, COVER_D, COVER_D, 4, n->round);
    img_dsc(&D[di][2], LV_COLOR_FORMAT_ARGB8888, THUMB_D, THUMB_D, 4, n->thumb);
    c1 = n->c1; c2 = n->c2; c3 = n->c3;
    fading = true;
    bool shown = pl && !pl_empty && !lv_obj_has_flag(bk[0], LV_OBJ_FLAG_HIDDEN);
    bool home = hero && !lv_obj_has_flag(hero, LV_OBJ_FLAG_HIDDEN) && !page_any();
    if (home && !shown && !cfg.reduce_motion && lv_image_get_src(hc[0])) { lv_image_set_src(hc[1], &D[di][1]); lv_obj_remove_flag(hc[1], LV_OBJ_FLAG_HIDDEN); anim(hc[1], a_iopa, 0, 255, 520, 0, faded); }
    else if (!shown || cfg.reduce_motion) { settle(); if (pl && !pl_empty) { lv_obj_remove_flag(bk[0], LV_OBJ_FLAG_HIDDEN); lv_obj_remove_flag(rd[0], LV_OBJ_FLAG_HIDDEN); } }
    else {
        lv_obj_t *t[] = { bk[1], rd[1], k_th[1] };
        for (int i = 0; i < 3; i++) {
            lv_image_set_src(t[i], &D[di][i]); lv_obj_remove_flag(t[i], LV_OBJ_FLAG_HIDDEN);
            anim(t[i], a_iopa, 0, 255, 520, 0, i ? NULL : faded);
        }
    }
    tint();
}
static void words(bool animate)
{
    if (pl && !pl_empty) {
        set_text(l_title, M.title); set_text(l_art, M.artist);
        lv_label_set_text(l_src, M.on_card ? IC_MEMORY "  Memory card" : IC_MUSIC_NOTE "  On this device");
        if (animate) { lv_obj_t *t[] = { l_src, l_title, l_art }; for (int i = 0; i < 3; i++) { anim(t[i], a_tx, 40, 0, 460, i * 55, NULL); anim(t[i], a_opa, 0, 255, 320, i * 55, NULL); } }
    }
    if (card) { set_text(k_title, M.title); set_text(k_art, M.artist); }
}
static void pl_gone(lv_event_t *e) { if (pl == lv_event_get_target_obj(e)) { settle(); pl = NULL; lv_anim_delete(&hd, a_both_x); } }
static void to_list(lv_event_t *e) { (void)e; page_open(&PG_SONGS); }
static void b_player(lv_obj_t *b)
{
    plat_music_get(&M);
    halo_init();
    settle();
    pl = b; pl_empty = M.n == 0;
    lv_obj_add_event_cb(b, pl_gone, LV_EVENT_DELETE, NULL);
    if (pl_empty) {
        lv_obj_t *i = txt(b, IC_VINYL_RECORD, &ic56, 0x7FB0FF); lv_obj_align(i, LV_ALIGN_CENTER, 0, -64);
        lv_obj_t *t = txt(b, M.scanning ? "Looking for songs" : "No songs yet", fnt(F_HEAD, true), 0xFFFFFF); lv_obj_align(t, LV_ALIGN_CENTER, 0, 2);
        t = txt(b, M.scanning ? "This takes a moment on a full memory card." : "Copy MP3 files to a FAT32 memory card, then put it in the slot.", fnt(F_BODY, false), WHITE2);
        lv_obj_set_width(t, 620); lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0); lv_obj_align(t, LV_ALIGN_CENTER, 0, 46);
        return;
    }
    for (int i = 0; i < 2; i++) { bk[i] = lv_image_create(b); if (i || !cov) lv_obj_add_flag(bk[i], LV_OBJ_FLAG_HIDDEN); }
    halo = lv_image_create(b); lv_obj_set_pos(halo, 200 - HD / 2, 262 - HD / 2);
    if (hpx) lv_image_set_src(halo, &hd);
    lv_obj_set_style_image_recolor_opa(halo, 255, 0);
    for (int i = 0; i < 2; i++) { rd[i] = lv_image_create(b); lv_obj_set_pos(rd[i], 200 - COVER_D / 2, 262 - COVER_D / 2); if (i || !cov) lv_obj_add_flag(rd[i], LV_OBJ_FLAG_HIDDEN); }
    if (cov) { lv_image_set_src(bk[0], &D[di][0]); lv_image_set_src(rd[0], &D[di][1]); }
    lv_obj_t *z = box(b, 200 - COVER_D / 2, 262 - COVER_D / 2, COVER_D, COVER_D);
    lv_obj_add_flag(z, LV_OBJ_FLAG_CLICKABLE);
    lv_event_code_t ev[] = { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST };
    for (int i = 0; i < 4; i++) lv_obj_add_event_cb(z, swipe, ev[i], NULL);

    l_src = txt(b, "", fnt(F_CAP, true), c1); lv_obj_set_pos(l_src, 408, 112);
    l_title = txt(b, "", fnt(F_HEAD + 1, true), 0xFFFFFF);
    lv_obj_set_pos(l_title, 408, 136); lv_obj_set_width(l_title, 362); lv_label_set_long_mode(l_title, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    l_art = txt(b, "", fnt(F_SUB, false), WHITE2);
    lv_obj_set_pos(l_art, 408, 140 + lv_font_get_line_height(fnt(F_HEAD + 1, true))); lv_obj_set_width(l_art, 362);
    lv_label_set_long_mode(l_art, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l_art, lv_font_get_line_height(fnt(F_SUB, false)));
    wave_make(&W1, b, 408 - KN, 208, 362 + 2 * KN, 92);
    b_shuf = round_btn(b, 432, 362, 54, IC_SHUFFLE, &ic24, 0x98A2B8, do_shuf);
    round_btn(b, 504, 362, 62, IC_SKIP_BACK, &ic32, 0xFFFFFF, do_prev);
    b_play = round_btn(b, 589, 362, 82, M.playing ? IC_PAUSE : IC_PLAY, &ic32, 0x0B0E17, do_toggle);
    bg(b_play, 0xFFFFFF, 41); lv_obj_set_style_bg_color(b_play, COL(0xCBD3E3), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(b_play, 255, LV_STATE_PRESSED);
    round_btn(b, 674, 362, 62, IC_SKIP_FORWARD, &ic32, 0xFFFFFF, do_next);
    b_rep = round_btn(b, 746, 362, 54, IC_REPEAT, &ic24, 0x98A2B8, do_rep);
    l_vol = txt(b, IC_SPEAKER_HIGH, &ic24, 0x98A2B8); lv_obj_set_pos(l_vol, 420, 429);
    set_text(l_vol, !cfg.volume ? IC_SPEAKER_X : cfg.volume < 50 ? IC_SPEAKER_LOW : IC_SPEAKER_HIGH);
    s_vol = lv_slider_create(b); lv_obj_remove_style_all(s_vol);
    lv_obj_set_pos(s_vol, 462, 438); lv_obj_set_size(s_vol, 296, 6); lv_obj_set_ext_click_area(s_vol, 18);
    lv_slider_set_range(s_vol, 0, 100); lv_slider_set_value(s_vol, cfg.volume, LV_ANIM_OFF);
    lv_obj_set_style_radius(s_vol, 3, 0); lv_obj_set_style_bg_color(s_vol, lv_color_white(), 0); lv_obj_set_style_bg_opa(s_vol, 55, 0);
    lv_obj_set_style_radius(s_vol, 3, LV_PART_INDICATOR); lv_obj_set_style_bg_opa(s_vol, 255, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_vol, 10, LV_PART_KNOB); lv_obj_set_style_bg_color(s_vol, lv_color_white(), LV_PART_KNOB); lv_obj_set_style_bg_opa(s_vol, 255, LV_PART_KNOB); lv_obj_set_style_pad_all(s_vol, 6, LV_PART_KNOB);
    lv_obj_add_event_cb(s_vol, do_vol, LV_EVENT_VALUE_CHANGED, NULL); lv_obj_add_event_cb(s_vol, do_vol, LV_EVENT_RELEASED, NULL);

    lv_obj_t *q = box(b, 0, 0, LV_SIZE_CONTENT, 44);
    lv_obj_align(q, LV_ALIGN_TOP_RIGHT, -26, 46);
    bg(q, 0xFFFFFF, 22); lv_obj_set_style_bg_opa(q, 30, 0); lv_obj_set_style_bg_opa(q, 80, LV_STATE_PRESSED);
    lv_obj_set_style_pad_hor(q, 18, 0); lv_obj_set_style_pad_column(q, 9, 0);
    lv_obj_set_flex_flow(q, LV_FLEX_FLOW_ROW); lv_obj_set_flex_align(q, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    txt(q, IC_PLAYLIST, &ic24, 0xFFFFFF); txt(q, "Songs", fnt(F_BODY, true), 0xFFFFFF);
    tap(q, to_list, NULL);
    words(false); tint();
    if (page_entering && !cfg.reduce_motion) {
        anim(bk[0], a_iopa, 0, 255, 420, 0, NULL);
        anim(rd[0], a_iopa, 0, 255, 380, 60, NULL); anim(rd[0], a_ty, 40, 0, 620, 60, NULL);
        anim(halo, a_iopa, 0, 255, 500, 260, NULL); anim(halo, a_ty, 40, 0, 620, 60, NULL);
        for (uint32_t i = 6, k = 0; i < lv_obj_get_child_count(b); i++, k++) enter_up(lv_obj_get_child(b, i), 2 + k / 2);
        for (int i = 0; i < NB; i++) hl[i] = 0;
    }
    wave_draw(&W1, false); halo_draw();
}
/* ================================================================ song list */
static lv_obj_t *rows; static int row_cur; static uint32_t row_lib; static bool row_play;
static void rows_gone(lv_event_t *e) { if (rows == lv_event_get_target_obj(e)) rows = NULL; }
static void pick(lv_event_t *e) { plat_music_play((intptr_t)lv_event_get_user_data(e)); }
static void mark(void)
{
    if (!rows) return;
    for (int k = 0; k < 2; k++) {
        int i = k ? M.cur : row_cur;
        if (i < 0 || i >= (int)lv_obj_get_child_count(rows)) continue;
        lv_obj_t *r = lv_obj_get_child(rows, i); bool on = i == M.cur;
        lv_label_set_text(lv_obj_get_child(lv_obj_get_child(r, 0), 0), on ? (M.playing ? IC_WAVEFORM : IC_PAUSE) : IC_MUSIC_NOTE);
        lv_obj_set_style_text_color(lv_obj_get_child(r, 1), COL(on ? T.accent : T.text), 0);
    }
    row_cur = M.cur; row_play = M.playing;
}
static void b_songs(lv_obj_t *b)
{
    plat_music_get(&M); row_lib = M.lib; row_cur = -1;
    if (!M.n) { lv_obj_t *t = txt(b, "No songs found", fnt(F_BODY, false), T.text2); lv_obj_set_style_pad_top(t, 90, 0); return; }
    char m[24]; snprintf(m, sizeof m, M.n == 1 ? "1 song" : "%d songs", M.n);
    lv_obj_t *h = txt(b, m, fnt(F_CAP, true), T.text2); lv_obj_set_width(h, 684);
    rows = box(b, 0, 0, 720, LV_SIZE_CONTENT);
    lv_obj_add_event_cb(rows, rows_gone, LV_EVENT_DELETE, NULL);
    bg(rows, T.row, 18); lv_obj_set_style_clip_corner(rows, false, 0);
    lv_obj_set_flex_flow(rows, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_ver(rows, 6, 0);
    static const uint32_t G[6][2] = { {0xF0508E, 0x7A2BC4}, {0x3F8BFF, 0x5B3FE0}, {0x2FCFB0, 0x0D6E7A}, {0xFFA85C, 0xD0476A}, {0xB06BFF, 0x4A2FB8}, {0xF2675A, 0x8E2560} };
    for (int i = 0; i < M.n; i++) {
        track_t t; if (!plat_music_track(i, &t)) break;
        lv_obj_t *r = box(rows, 0, 0, 720, 66);
        lv_obj_set_style_bg_color(r, COL(T.row_press), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(r, 255, LV_STATE_PRESSED); lv_obj_set_style_radius(r, 14, 0);
        lv_obj_t *q = box(r, 14, 9, 48, 48); int g = ((uint8_t)t.title[0] + t.ms / 1000) % 6;
        bg(q, G[g][0], 13); lv_obj_set_style_bg_grad_color(q, COL(G[g][1]), 0); lv_obj_set_style_bg_grad_dir(q, LV_GRAD_DIR_VER, 0);
        lv_obj_t *ic = txt(q, IC_MUSIC_NOTE, &ic24, 0xFFFFFF); lv_obj_center(ic);
        lv_obj_t *l = txt(r, t.title, fnt(F_BODY, true), T.text); lv_obj_set_pos(l, 78, 10); lv_obj_set_width(l, 510); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(fnt(F_BODY, true)));
        l = txt(r, t.artist, fnt(F_CAP, false), T.text2); lv_obj_set_pos(l, 78, 13 + lv_font_get_line_height(fnt(F_BODY, true))); lv_obj_set_width(l, 510); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(fnt(F_CAP, false)));
        clock_ms(m, sizeof m, t.ms); l = txt(r, m, fnt(F_CAP, false), T.text2); lv_obj_align(l, LV_ALIGN_RIGHT_MID, -20, 0);
        tap(r, pick, (void *)(intptr_t)i);
    }
    mark();
}
const page_t PG_MUSIC = { .title = "Music", .build = b_player, .full = true }, PG_SONGS = { .title = "Songs", .build = b_songs };

/* =========================================================== card in the panel */
bool mus_has(void) { return M.n > 0 && M.cur >= 0; }
lv_obj_t *mus_card(lv_obj_t *p, int x, int y, int w)
{
    card = box(p, x, y, w, 150);
    bg(card, 0x141826, 24);
    lv_obj_set_style_bg_grad_dir(card, LV_GRAD_DIR_HOR, 0);
    for (int i = 0; i < 2; i++) { k_th[i] = lv_image_create(card); lv_obj_set_pos(k_th[i], 22, 23); if (i) lv_obj_add_flag(k_th[i], LV_OBJ_FLAG_HIDDEN); }
    if (cov) lv_image_set_src(k_th[0], &D[di][2]);
    k_title = txt(card, "", fnt(F_BODY, true), 0xFFFFFF); lv_obj_set_pos(k_title, 148, 14); lv_obj_set_width(k_title, 330); lv_label_set_long_mode(k_title, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    k_art = txt(card, "", fnt(0, false), WHITE2); lv_obj_set_pos(k_art, 148, 42); lv_obj_set_width(k_art, 330); lv_label_set_long_mode(k_art, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(k_art, 20);
    wave_make(&W2, card, 148 - KN, 58, w - 148 - 22 + 2 * KN, 68);
    lv_obj_set_style_text_font(W2.now, fnt(0, false), 0); lv_obj_set_style_text_font(W2.end, fnt(0, false), 0);
    round_btn(card, w - 178, 38, 52, IC_SKIP_BACK, &ic24, 0xFFFFFF, do_prev);
    k_play = round_btn(card, w - 114, 38, 56, IC_PLAY, &ic24, 0x0B0E17, do_toggle);
    bg(k_play, 0xFFFFFF, 28); lv_obj_set_style_bg_color(k_play, COL(0xCBD3E3), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(k_play, 255, LV_STATE_PRESSED);
    round_btn(card, w - 50, 38, 52, IC_SKIP_FORWARD, &ic24, 0xFFFFFF, do_next);
    tint(); words(false);
    return card;
}
/* ================================================== cover and spectrum on the home screen */
lv_obj_t *mus_hero(lv_obj_t *p, int cx, int cy, lv_event_cb_t open)
{
    halo_init();
    hero = box(p, cx - HD / 2, cy - HD / 2, HD, HD);
    halo2 = lv_image_create(hero); if (hpx) lv_image_set_src(halo2, &hd);
    lv_obj_set_style_image_recolor_opa(halo2, 255, 0);
    for (int i = 0; i < 2; i++) { hc[i] = lv_image_create(hero); lv_obj_set_pos(hc[i], (HD - COVER_D) / 2, (HD - COVER_D) / 2); if (i) lv_obj_add_flag(hc[i], LV_OBJ_FLAG_HIDDEN); }
    lv_obj_t *z = box(hero, (HD - COVER_D) / 2, (HD - COVER_D) / 2, COVER_D, COVER_D);
    tap(z, open, NULL); lv_obj_add_flag(z, LV_OBJ_FLAG_EVENT_BUBBLE); lv_obj_add_flag(hero, LV_OBJ_FLAG_EVENT_BUBBLE);
    h_play = round_btn(hero, HD / 2 + 86, HD / 2 + 86, 64, IC_PLAY, &ic32, 0xFFFFFF, do_toggle);
    bg(h_play, 0x0B0E17, 32); lv_obj_set_style_bg_opa(h_play, 215, 0); lv_obj_set_style_bg_color(h_play, lv_color_white(), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(h_play, 120, LV_STATE_PRESSED);
    lv_obj_add_flag(hero, LV_OBJ_FLAG_HIDDEN);
    return hero;
}
bool mus_hero_show(bool on)                // true: it is there
{
    on = on && hero && cov && M.cur >= 0 && (M.playing || M.pos > 0);
    if (on == lv_obj_has_flag(hero, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_set_flag(hero, LV_OBJ_FLAG_HIDDEN, !on); h_still = false;
        if (on) { if (!fading) lv_image_set_src(hc[0], &D[di][1]); play_icon(h_play); tint(); if (!cfg.reduce_motion) { anim(hero, a_tx, 60, 0, 560, 60, NULL); for (int i = 0; i < 2; i++) anim(hc[i], a_iopa, 0, 255, 420, 60, NULL); anim(halo2, a_iopa, 0, 255, 520, 160, NULL); for (int i = 0; i < NB; i++) hl[i] = 0; } }
    }
    return on;
}
void mus_home(char *b, size_t n) { if (M.artist[0]) snprintf(b, n, "%s\n%s", M.title, M.artist); else snprintf(b, n, "%s", M.title); }
/* =================================================================== heartbeat */
void mus_line(char *b, size_t n)           // for the home screen
{
    if (M.scanning && !M.n) snprintf(b, n, "Looking for songs");
    else if (M.playing) snprintf(b, n, "Playing %s", M.title);
    else if (M.n) snprintf(b, n, M.n == 1 ? "1 song" : "%d songs", M.n);
    else snprintf(b, n, "Plays MP3 files from a memory card");
}
bool mus_playing(void) { return M.playing; }
static void beat(lv_timer_t *t)
{
    (void)t;
    if (ui_asleep()) return;
    static uint32_t lib; static int cur = -2; static bool was; static char err[64], name[72];
    plat_music_get(&M);
    cover_new();
    bool panel = panel_open(), seen = pl && !pl_empty && page_top(&PG_MUSIC) && !panel, home = hero && !lv_obj_has_flag(hero, LV_OBJ_FLAG_HIDDEN) && !page_any() && !panel;
    pl_front = seen;
    if (seen && !lv_obj_has_state(s_vol, LV_STATE_PRESSED) && lv_slider_get_value(s_vol) != cfg.volume) { lv_slider_set_value(s_vol, cfg.volume, LV_ANIM_OFF); vol_ic(); }
    if (M.lib != lib) { lib = M.lib; if (page_top(&PG_SONGS) || (page_top(&PG_MUSIC) && pl && pl_empty != (M.n == 0))) page_rebuild(); }
    if (M.cur != cur || strcmp(name, M.title)) { bool f = cur == -2; cur = M.cur; strcpy(name, M.title); words(!f); W1.still = W2.still = false; mark(); }
    if (M.playing != was) { was = M.playing; if (pl && !pl_empty) play_icon(b_play); if (card) play_icon(k_play); if (hero) play_icon(h_play); mark(); W1.still = W2.still = false; }
    if (strcmp(err, M.err)) { strcpy(err, M.err); if (err[0]) toast(IC_WARNING_CIRCLE, T.danger, err); }
    if (!seen && !panel && !home) return;
    if (M.playing) plat_music_bands(bands);
    float e = 0; for (int i = 0; i < 9; i++) e += bands[i];
    e = M.playing ? LV_MIN(1.f, e / 9 / 215.f) : 0;
    energy += (e - energy) * (e > energy ? .45f : .12f);
    phase += .035f + .075f * energy;
    bool mv = M.playing || energy > .02f;
    if (home) halo_draw();
    if (seen) { halo_draw(); if (W1.o) wave_draw(&W1, mv); }
    if (panel && card && W2.o) { play_icon(k_play); wave_draw(&W2, mv); }
}
void mus_init(void) { lv_timer_create(beat, 33, NULL); }
