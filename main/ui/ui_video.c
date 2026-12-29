// Videos: everything there is to watch as cards with a small picture, and the player with the same controls as Music.
#include "ui.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include "../video/video.h"
#include "../music.h"
#include "../games.h"
#include "../share/share.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_attr.h"
#define BIG_MEM EXT_RAM_BSS_ATTR                 // the fast memory is small
#else
#define BIG_MEM
#endif
#define AMB 0xFFAE00
#define INK 0x17130B
#define BLU 0x1C9AD6
#define COR 0xF2604D
#define CARDS 90
#define CW 720
static const lv_font_t *fit(int step, bool semi) { return fnt(LV_MIN(step, step + 1 - cfg.text_size), semi); }
static void clock_ms(char *b, size_t n, uint32_t ms) { unsigned s = (ms + 250) / 1000; if (s >= 3600) snprintf(b, n, "%u:%02u:%02u", s / 3600, s / 60 % 60, s % 60); else snprintf(b, n, "%u:%02u", s / 60, s % 60); }
static void set_text(lv_obj_t *l, const char *s) { if (strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }
static void line(lv_obj_t *l, int x, int y, int w, const lv_font_t *f) { lv_obj_set_pos(l, x, y); lv_obj_set_width(l, w); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(f)); }
static lv_obj_t *dot(lv_obj_t *p, int cx, int cy, int d, uint32_t c, int a) { lv_obj_t *o = box(p, cx - d / 2, cy - d / 2, d, d); bg(o, c, LV_RADIUS_CIRCLE); lv_obj_set_style_bg_opa(o, a, 0); return o; }

/* ================================================================== the list */
static lv_obj_t *grid; static BIG_MEM lv_image_dsc_t td[CARDS]; static BIG_MEM lv_obj_t *ti[CARDS]; static uint32_t rev_; static volatile bool queued; static bool asked, fresh = true;
static void look_job(void *u) { (void)u; vid_look(); queued = false; }
static void look(void) { if (!queued) { queued = true; asked = true; plat_work(look_job, NULL); } }
static void grid_gone(lv_event_t *e) { if (grid == lv_event_get_target_obj(e)) grid = NULL; }
static void explain(void) { dialog(IC_FILM_STRIP, AMB, "This one needs your PC", "The board plays its own kind of video. Send this file with Share in handsDeveloper: it is turned into the right kind on the way.", "OK", NULL, NULL, NULL); }
static void open_cb(lv_event_t *e) { int i = (intptr_t)lv_event_get_user_data(e); if (i >= vid_n) return; if (vids[i].ok) video_watch(vids[i].path); else explain(); }
static void share_cb(lv_event_t *e) { (void)e; page_open(&PG_SHARE); }
static void picture_for(int i)
{
    if (td[i].data || !vids[i].thumb || !ti[i]) return;
    td[i] = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = VT_W, .h = VT_H, .stride = VT_W * 2 }, .data_size = VT_W * VT_H * 2, .data = (const uint8_t *)vids[i].thumb };
    lv_image_cache_drop(&td[i]); lv_image_set_src(ti[i], &td[i]); lv_obj_remove_flag(ti[i], LV_OBJ_FLAG_HIDDEN);
}
static void b_videos(lv_obj_t *b)
{
    if (fresh) { fresh = false; look(); }
    rev_ = vid_rev; char s[140]; memset(ti, 0, sizeof ti); memset(td, 0, sizeof td); int n = vid_n < CARDS ? vid_n : CARDS;
    if (!n) {
        lv_obj_t *c = box(b, 0, 0, CW, 340); bg(c, T.row, 36); bool busy = queued || !vid_rev;
        lv_obj_t *d = dot(c, CW / 2, 88, 104, busy ? BLU : AMB, 255), *l = txt(d, IC_FILM_STRIP, &ic56, INK); lv_obj_center(l);
        l = txt(c, busy ? "Looking for videos" : "No videos yet", fit(F_HEAD, true), T.text); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 156);
        l = txt(c, busy ? "This takes a moment on a full memory card." : "Send some from your PC with Share. handsDeveloper turns MP4 and nearly every other kind into the one the board plays.", fit(F_BODY, false), T.text2); lv_obj_set_width(l, 560); lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 200);
        if (!busy) { lv_obj_t *q = box(c, CW / 2 - 120, 262, 240, 56); bg(q, AMB, 28); lv_obj_set_style_bg_color(q, COL(0xD99400), LV_STATE_PRESSED); l = txt(q, "Open Share", fit(F_BODY, true), INK); lv_obj_center(l); tap(q, share_cb, NULL); }
        return;
    }
    int ok = 0; for (int i = 0; i < vid_n; i++) ok += vids[i].ok;
    if (vid_n > CARDS) snprintf(s, sizeof s, "%d videos, the first %d are shown", vid_n, CARDS); else snprintf(s, sizeof s, vid_n == 1 ? "1 video" : "%d videos", vid_n);
    if (ok < vid_n) { int z = strlen(s); snprintf(s + z, sizeof s - z, vid_n - ok == 1 ? "  ·  1 needs your PC first" : "  ·  %d need your PC first", vid_n - ok); }
    lv_obj_t *h = txt(b, s, fnt(F_CAP, true), T.text2); lv_obj_set_width(h, CW - 16);
    const lv_font_t *f = fit(F_BODY, true), *g = fit(F_CAP, false); int lh = lv_font_get_line_height(f), ch = VT_H + 20 + lh + lv_font_get_line_height(g);
    grid = box(b, 0, 0, CW, (n + 2) / 3 * (ch + 18)); lv_obj_add_event_cb(grid, grid_gone, LV_EVENT_DELETE, NULL);
    static const uint32_t C[5] = { AMB, BLU, COR, 0x3CC47C, 0xB06BE0 };
    for (int i = 0; i < n; i++) {
        const vid_t *v = &vids[i]; lv_obj_t *c = box(grid, i % 3 * (VT_W + 18), i / 3 * (ch + 18), VT_W, ch); bg(c, T.row, 28); lv_obj_set_style_clip_corner(c, true, 0); lv_obj_set_style_bg_color(c, COL(T.row_press), LV_STATE_PRESSED);
        lv_obj_t *p = box(c, 0, 0, VT_W, VT_H); bg(p, v->ok ? C[i % 5] : T.key2, 0); dot(p, VT_W / 2, VT_H / 2, 190, 0xFFFFFF, 46); lv_obj_t *l = txt(dot(p, VT_W / 2, VT_H / 2, 76, 0xFFFFFF, v->ok ? 90 : 60), v->ok ? IC_FILM_STRIP : IC_LAPTOP, &ic32, INK); lv_obj_center(l);
        ti[i] = lv_image_create(p); lv_obj_add_flag(ti[i], LV_OBJ_FLAG_HIDDEN); picture_for(i);
        if (v->ok) {
            clock_ms(s, sizeof s, v->ms); lv_obj_t *q = box(p, 0, 0, LV_SIZE_CONTENT, 28); bg(q, INK, 14); lv_obj_set_style_bg_opa(q, 215, 0); lv_obj_set_style_pad_hor(q, 11, 0); lv_obj_align(q, LV_ALIGN_BOTTOM_RIGHT, -10, -10); l = txt(q, s, fnt(0, true), 0xFFFFFF); lv_obj_align(l, LV_ALIGN_LEFT_MID, 0, 0);
            q = dot(p, 30, VT_H - 28, 40, 0xFFFFFF, 255); l = txt(q, IC_PLAY, &ic18, INK); lv_obj_center(l);
        }
        char nm[100]; show_name(nm, sizeof nm, v->name); l = txt(c, nm, f, v->ok ? T.text : T.text2); line(l, 14, VT_H + 9, VT_W - 28, f);
        l = txt(c, !v->ok ? "Send it with Share" : v->vol ? "Memory card" : "On the board", g, T.text2); line(l, 14, VT_H + 9 + lh, VT_W - 28, g); tap(c, open_cb, (void *)(intptr_t)i);
    }
}
static void t_videos(void) { if (rev_ != vid_rev || (!queued && !vid_n && asked)) { asked = false; page_swap(grid ? lv_obj_get_scroll_y(lv_obj_get_parent(grid)) : 0, false); return; } for (int i = 0; i < vid_n && i < CARDS; i++) picture_for(i); }
static void c_videos(void) { vid_look_stop(); fresh = true; }

/* ================================================================ the player */
static struct { lv_obj_t *root, *im, *top, *low, *bar, *a, *b, *name, *play, *shuf, *rep, *vol_ic, *vol, *spin, *msg; lv_image_dsc_t d[2]; int k; uint32_t rev, hide_at, woke; bool shown, drag, over, music; char path[200]; } P;
static BIG_MEM struct { char path[200]; uint32_t ms; } last[10]; static int last_n; static lv_timer_t *beat_;
static uint32_t resume(const char *p) { for (int i = 0; i < 10; i++) if (last[i].ms && !strcmp(last[i].path, p)) return last[i].ms; return 0; }
static void remember(void)
{
    vp_t v; vp_get(&v); if (!P.path[0] || !v.dur) return; uint32_t at = v.pos > 10000 && v.pos + 10000 < v.dur && !v.ended ? v.pos : 0; int i = 0; while (i < 10 && strcmp(last[i].path, P.path)) i++;
    if (i == 10) { if (!at) return; i = last_n++ % 10; }
    strcpy(last[i].path, P.path); last[i].ms = at;
}
static void a_low(void *o, int32_t v) { (void)o; lv_obj_set_style_translate_y(P.low, v, 0); lv_obj_set_style_translate_y(P.top, -v / 2, 0); }
static void gone_cb(lv_anim_t *a) { (void)a; if (P.root && !P.shown) { lv_obj_add_flag(P.low, LV_OBJ_FLAG_HIDDEN); lv_obj_add_flag(P.top, LV_OBJ_FLAG_HIDDEN); } }
static lv_obj_t *head(void) { return P.root ? lv_obj_get_child(lv_obj_get_parent(P.root), 1) : NULL; }           // Back, made by the page itself
static void controls(bool on)
{
    if (!P.root || P.shown == on) return;
    P.shown = on; lv_obj_t *h = head(); if (h) lv_obj_set_flag(h, LV_OBJ_FLAG_HIDDEN, !on);
    bar_show(on); lv_anim_delete(P.low, a_low); if (on) { lv_obj_remove_flag(P.low, LV_OBJ_FLAG_HIDDEN); lv_obj_remove_flag(P.top, LV_OBJ_FLAG_HIDDEN); }
    anim(P.low, a_low, on ? 60 : lv_obj_get_style_translate_y(P.low, 0), on ? 0 : 200, on ? 260 : 220, 0, gone_cb);
}
static void stay(void) { P.hide_at = lv_tick_get() + 3800; }
static void words(void)
{
    int i = vid_find(P.path); char nm[100]; const char *s = strrchr(P.path, '/'); if (i >= 0) show_name(nm, sizeof nm, vids[i].name); else show_name(nm, sizeof nm, s ? s + 1 : P.path); lv_label_set_text(P.name, nm);
}
static void start(const char *path) { snprintf(P.path, sizeof P.path, "%s", path); P.over = false; vp_open(path, resume(path)); if (P.root) { words(); controls(true); stay(); } }
static int step(int dir, bool by_itself)
{
    int n = vid_n, at = vid_find(P.path), ok = 0; for (int i = 0; i < n; i++) ok += vids[i].ok; if (at < 0 || !ok) return -1;
    if (by_itself && cfg.repeat == REPEAT_ONE) return at;
    if (cfg.shuffle && ok > 1) { int r; do r = lv_rand(0, n - 1); while (r == at || !vids[r].ok); return r; }
    for (int k = 1; k <= n; k++) { int i = at + dir * k; if (by_itself && i >= n && cfg.repeat == REPEAT_OFF) return -1; i = (i % n + n) % n; if (vids[i].ok) return i; }
    return -1;
}
static void go(int dir) { int i = step(dir, false); if (i < 0) return; remember(); if (!strcmp(vids[i].path, P.path)) { vp_seek(0); vp_play(true); } else start(vids[i].path); stay(); }
static void toggle(void) { vp_t v; vp_get(&v); if (!v.on) return; P.over = false; vp_play(!v.playing); controls(true); stay(); }
static void play_cb(lv_event_t *e) { (void)e; toggle(); }
static void next_cb(lv_event_t *e) { (void)e; go(1); }
static void prev_cb(lv_event_t *e) { (void)e; vp_t v; vp_get(&v); if (v.pos > 4000) { vp_seek(0); vp_play(true); stay(); } else go(-1); }        // first to the start, then to the one before
static void modes(void) { lv_obj_set_style_text_color(lv_obj_get_child(P.shuf, 0), COL(cfg.shuffle ? AMB : 0xC9D1E0), 0); lv_obj_set_style_text_color(lv_obj_get_child(P.rep, 0), COL(cfg.repeat ? AMB : 0xC9D1E0), 0); lv_label_set_text(lv_obj_get_child(P.rep, 0), cfg.repeat == REPEAT_ONE ? IC_REPEAT_ONCE : IC_REPEAT); }
static void shuf_cb(lv_event_t *e) { (void)e; cfg.shuffle = !cfg.shuffle; plat_cfg_save(); modes(); stay(); toast(IC_SHUFFLE, AMB, cfg.shuffle ? "Shuffle on" : "Shuffle off"); }
static void rep_cb(lv_event_t *e) { (void)e; cfg.repeat = (cfg.repeat + 1) % 3; plat_cfg_save(); modes(); stay(); toast(cfg.repeat == REPEAT_ONE ? IC_REPEAT_ONCE : IC_REPEAT, AMB, cfg.repeat == REPEAT_ONE ? "Repeating this video" : cfg.repeat ? "Repeating all videos" : "Repeat off"); }
static void vol_look(void) { set_text(P.vol_ic, !cfg.volume ? IC_SPEAKER_X : cfg.volume < 50 ? IC_SPEAKER_LOW : IC_SPEAKER_HIGH); }
static void vol_cb(lv_event_t *e) { cfg.volume = lv_slider_get_value(P.vol); plat_music_volume(cfg.volume); vol_look(); stay(); if (lv_event_get_code(e) == LV_EVENT_RELEASED) plat_cfg_save(); }
static void bar_cb(lv_event_t *e)
{
    lv_event_code_t c = lv_event_get_code(e); vp_t v; vp_get(&v); stay();
    if (c == LV_EVENT_PRESSED || c == LV_EVENT_VALUE_CHANGED) { P.drag = true; char b[16]; clock_ms(b, sizeof b, (uint64_t)v.dur * lv_slider_get_value(P.bar) / 1000); set_text(P.a, b); }
    if (c == LV_EVENT_RELEASED) { P.drag = P.over = false; vp_seek((uint64_t)v.dur * lv_slider_get_value(P.bar) / 1000); }
    if (c == LV_EVENT_PRESS_LOST) P.drag = false;
}
static void touch(lv_event_t *e)            // a tap shows or hides the controls, a swipe goes to the next one
{
    static lv_point_t a; lv_point_t p; lv_indev_get_point(lv_indev_active(), &p); if (lv_event_get_code(e) == LV_EVENT_PRESSED) { a = p; return; }
    int dx = p.x - a.x, dy = p.y - a.y; if (LV_ABS(dx) > 90 && LV_ABS(dx) > 2 * LV_ABS(dy)) go(dx < 0 ? 1 : -1); else if (LV_ABS(dx) < 16 && LV_ABS(dy) < 16) { controls(!P.shown); stay(); }
}
static lv_obj_t *slider(lv_obj_t *p, int x, int y, int w, int h, int max, int v, lv_event_cb_t cb)
{
    lv_obj_t *s = lv_slider_create(p); lv_obj_remove_style_all(s); lv_obj_set_pos(s, x, y); lv_obj_set_size(s, w, h); lv_obj_set_ext_click_area(s, 18); lv_slider_set_range(s, 0, max); lv_slider_set_value(s, v, LV_ANIM_OFF); lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLL_CHAIN | LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_style_radius(s, h / 2, 0); lv_obj_set_style_bg_color(s, lv_color_white(), 0); lv_obj_set_style_bg_opa(s, 80, 0); lv_obj_set_style_radius(s, h / 2, LV_PART_INDICATOR); lv_obj_set_style_bg_color(s, COL(AMB), LV_PART_INDICATOR); lv_obj_set_style_bg_opa(s, 255, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s, LV_RADIUS_CIRCLE, LV_PART_KNOB); lv_obj_set_style_bg_color(s, lv_color_white(), LV_PART_KNOB); lv_obj_set_style_bg_opa(s, 255, LV_PART_KNOB); lv_obj_set_style_pad_all(s, h >= 8 ? 8 : 6, LV_PART_KNOB);
    lv_event_code_t ev[] = { LV_EVENT_PRESSED, LV_EVENT_VALUE_CHANGED, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST }; for (int i = 0; i < 4; i++) lv_obj_add_event_cb(s, cb, ev[i], NULL);
    return s;
}
static lv_obj_t *key(lv_obj_t *p, int cx, int cy, int d, const char *ic, const lv_font_t *f, uint32_t fg, lv_event_cb_t cb)
{
    lv_obj_t *b = box(p, cx - d / 2, cy - d / 2, d, d); lv_obj_set_style_radius(b, d / 2, 0); lv_obj_set_style_bg_color(b, lv_color_white(), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(b, 60, LV_STATE_PRESSED); lv_obj_t *l = txt(b, ic, f, fg); lv_obj_center(l); tap(b, cb, NULL); return b;
}
static void shadow(lv_obj_t *o, int a, int b) { lv_obj_set_style_bg_color(o, lv_color_black(), 0); lv_obj_set_style_bg_grad_color(o, lv_color_black(), 0); lv_obj_set_style_bg_opa(o, 255, 0); lv_obj_set_style_bg_main_opa(o, a, 0); lv_obj_set_style_bg_grad_opa(o, b, 0); lv_obj_set_style_bg_grad_dir(o, LV_GRAD_DIR_VER, 0); }
static void beat(lv_timer_t *t)
{
    (void)t; if (!P.root || !page_any()) return;
    vp_t v; vp_get(&v); int w, h, st; uint32_t r; const uint16_t *px = vp_take(&w, &h, &st, &r);
    if (px && r != P.rev) {
        P.rev = r; P.k = !P.k; lv_image_dsc_t *d = &P.d[P.k]; *d = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = w, .h = h, .stride = st * 2 }, .data_size = st * h * 2, .data = (const uint8_t *)px };
        lv_image_cache_drop(d); lv_image_set_src(P.im, d); lv_obj_remove_flag(P.im, LV_OBJ_FLAG_HIDDEN); lv_obj_center(P.im);
    }
    uint32_t now = lv_tick_get(); lv_obj_set_flag(P.spin, LV_OBJ_FLAG_HIDDEN, !v.waiting); bool bad = v.err[0]; lv_obj_set_flag(P.msg, LV_OBJ_FLAG_HIDDEN, !bad); if (bad) { set_text(P.msg, v.err); lv_obj_add_flag(P.im, LV_OBJ_FLAG_HIDDEN); controls(true); }
    if (v.playing && now - P.woke > 1000) { P.woke = now; lv_display_trigger_activity(NULL); }            // the screen stays on
    if (v.ended && !P.over) { P.over = true; int i = step(1, true); if (i < 0) { controls(true); } else if (!strcmp(vids[i].path, P.path)) { vp_seek(0); vp_play(true); P.over = false; } else { remember(); start(vids[i].path); controls(false); } }
    if (P.shown && v.playing && !P.drag && !panel_open() && !dialog_any() && (int32_t)(now - P.hide_at) > 0) controls(false);
    if (!P.shown) return;
    set_text(lv_obj_get_child(P.play, 0), v.playing ? IC_PAUSE : IC_PLAY); if (P.drag) return;
    char b[16]; int k = v.dur ? (uint64_t)v.pos * 1000 / v.dur : 0; if (lv_slider_get_value(P.bar) != k) lv_slider_set_value(P.bar, k, LV_ANIM_OFF);
    clock_ms(b, sizeof b, v.pos); set_text(P.a, b); clock_ms(b, sizeof b, v.dur); set_text(P.b, b);
    if (!lv_obj_has_state(P.vol, LV_STATE_PRESSED) && lv_slider_get_value(P.vol) != cfg.volume) { lv_slider_set_value(P.vol, cfg.volume, LV_ANIM_OFF); vol_look(); }
}
static void p_gone(lv_event_t *e) { if (P.root == lv_event_get_target_obj(e)) P.root = NULL; }
static void b_video(lv_obj_t *b)
{
    P.root = b; lv_obj_add_event_cb(b, p_gone, LV_EVENT_DELETE, NULL); bg(b, 0x000000, 0); lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE); lv_obj_remove_flag(b, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(b, touch, LV_EVENT_PRESSED, NULL); lv_obj_add_event_cb(b, touch, LV_EVENT_RELEASED, NULL);
    P.im = lv_image_create(b); lv_obj_add_flag(P.im, LV_OBJ_FLAG_HIDDEN); P.rev = 0;
    P.spin = spinner(b, 52); lv_obj_center(P.spin); P.msg = txt(b, "", fnt(F_BODY, false), 0xDCE3F0); lv_obj_set_width(P.msg, 560); lv_obj_set_style_text_align(P.msg, LV_TEXT_ALIGN_CENTER, 0); lv_obj_align(P.msg, LV_ALIGN_CENTER, 0, -30); lv_obj_add_flag(P.msg, LV_OBJ_FLAG_HIDDEN);
    P.top = box(b, 0, 0, SW, 130); shadow(P.top, 190, 0); const lv_font_t *f = fit(F_SUB, true); P.name = txt(P.top, "", f, 0xFFFFFF); line(P.name, SW - 24 - 480, 48, 480, f); lv_obj_set_style_text_align(P.name, LV_TEXT_ALIGN_RIGHT, 0);
    P.low = box(b, 0, SH - 190, SW, 190); shadow(P.low, 0, 225);
    P.bar = slider(P.low, 32, 66, SW - 64, 8, 1000, 0, bar_cb); P.a = txt(P.low, "0:00", fnt(F_CAP, true), 0xFFFFFF); lv_obj_set_pos(P.a, 32, 86); P.b = txt(P.low, "0:00", fnt(F_CAP, true), 0xE4E9F4); lv_obj_set_width(P.b, 110); lv_obj_set_style_text_align(P.b, LV_TEXT_ALIGN_RIGHT, 0); lv_obj_set_pos(P.b, SW - 32 - 110, 86);
    P.shuf = key(P.low, 220, 138, 58, IC_SHUFFLE, &ic24, 0xC9D1E0, shuf_cb); key(P.low, 306, 138, 64, IC_SKIP_BACK, &ic32, 0xFFFFFF, prev_cb);
    P.play = key(P.low, 400, 138, 82, IC_PAUSE, &ic32, INK, play_cb); bg(P.play, AMB, 41); lv_obj_set_style_bg_color(P.play, COL(0xD99400), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(P.play, 255, LV_STATE_PRESSED);
    key(P.low, 494, 138, 64, IC_SKIP_FORWARD, &ic32, 0xFFFFFF, next_cb); P.rep = key(P.low, 580, 138, 58, IC_REPEAT, &ic24, 0xC9D1E0, rep_cb);
    P.vol_ic = txt(P.low, IC_SPEAKER_HIGH, &ic24, 0xE4E9F4); lv_obj_set_pos(P.vol_ic, 634, 126); P.vol = slider(P.low, 672, 135, 96, 6, 100, cfg.volume, vol_cb); vol_look(); modes(); words();
    P.shown = true; P.drag = false; stay(); if (!beat_) beat_ = lv_timer_create(beat, 8, NULL); lv_timer_resume(beat_);
}
static void c_video(void)
{
    remember(); vp_close(); if (P.root) { lv_obj_add_flag(P.im, LV_OBJ_FLAG_HIDDEN); lv_image_set_src(P.im, NULL); } P.root = NULL; if (beat_) lv_timer_pause(beat_);
    if (!P.shown) bar_show(true);
    P.shown = false; P.path[0] = 0;
}
void video_watch(const char *path)
{
    music_t m; plat_music_get(&m); if (m.playing) plat_music_toggle();                            // one sound at a time
    P.root = NULL; start(path); page_open(&PG_VIDEO); if (!vid_rev) look();
}
void videos_home(char *b, size_t n) { if (vid_n) snprintf(b, n, vid_n == 1 ? "1 video" : "%d videos", vid_n); else snprintf(b, n, "Films and clips, in full screen"); }
const page_t PG_VIDEOS = { .title = "Videos", .build = b_videos, .tick = t_videos, .closed = c_videos }, PG_VIDEO = { .title = "Video", .build = b_video, .closed = c_video, .full = true };
