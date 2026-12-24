#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define X0 48
#define Y0 58
#define BIG 112
#define SM 76
#define GAP 14
#define STEP (SM + GAP)

static const struct { const char *name, *line; uint32_t a, b; } APP[NAPP] = {
    { "Settings", "Network, display and system", 0x3F6BFF, 0x1B2F9E },
    { "Music", "Plays MP3 files", 0xF0508E, 0x7A2BC4 },
    { "Photos", "Coming in a later version", 0x2FCFB0, 0x0D6E7A },
    { "Weather", "Forecast for anywhere", 0xFFA85C, 0xC4553F },
    { "Games", "Coming in a later version", 0xF2505A, 0x7E1F6E },
};
static const lv_image_dsc_t *ICON[NAPP] = { &app_icon_0, &app_icon_1, &app_icon_2, &app_icon_3, &app_icon_4 };
static lv_obj_t *art_a, *art_b, *tile[NAPP], *icon[NAPP], *ring, *name_, *title, *line_, *open_, *cards, *card[3], *val[3];
static int pos, focus, shown = -1;       // pos: scroll position, 1000 per app
static lv_timer_t *art_t;
static bool hero;
static int moved;                         // the current touch turned into a drag

static void place(void)
{
    float p = pos / 1000.f;
    int k = (int)floorf(p);
    float f = p - k;
    for (int i = 0; i < NAPP; i++) {
        float x[2];
        for (int j = 0; j < 2; j++) {
            int d = i - (k + j);
            x[j] = d <= 0 ? X0 + d * STEP : X0 + BIG + GAP + (d - 1) * STEP;
        }
        float near = 1.f - fabsf(i - p);
        if (near < 0) near = 0;
        int s = lroundf(SM + (BIG - SM) * near), xx = lroundf(x[0] * (1 - f) + x[1] * f);
        lv_obj_set_pos(tile[i], xx, Y0);
        lv_obj_set_size(tile[i], s, s);
        lv_obj_set_style_radius(tile[i], 16 + (int)(8 * near), 0);
        lv_image_set_scale(icon[i], 256 * s * 58 / (100 * 72));
        lv_obj_set_pos(icon[i], (s - 72) / 2, (s - 72) / 2);
    }
    // the ring hugs whichever tile is closest and fades while travelling between two
    float away = fabsf(p - lroundf(p)) * 2;
    lv_obj_t *t = tile[LV_CLAMP(0, (int)lroundf(p), NAPP - 1)];
    int s = lv_obj_get_style_width(t, 0);
    lv_obj_set_pos(ring, lv_obj_get_style_x(t, 0) - 6, Y0 - 6);
    lv_obj_set_size(ring, s + 12, s + 12);
    lv_obj_set_style_border_opa(ring, (lv_opa_t)(255 * (1 - away)), 0);
}
static void a_pos(void *v, int32_t x) { (void)v; pos = x; place(); }

/* ---- live values on the Settings preview cards ---- */
static void card_vals(void)
{
    static wifi_info_t w;
    char b[48];
    plat_wifi_get(&w);
    lv_label_set_text(val[0], w.state == NET_CONNECTED ? w.ssid : w.state == NET_CONNECTING ? "Connecting" : w.state == NET_OFF ? "Wi-Fi off" : "Offline");
    snprintf(b, sizeof b, "%d%% bright", cfg.brightness);
    lv_label_set_text(val[1], b);
    upd_info_t u; plat_upd_get(&u);
    lv_label_set_text(val[2], u.state == UPD_AVAILABLE ? "Update ready" : "v" OS_VERSION);
}
static void music_line(void)
{
    bool h = mus_hero_show(focus == 1); char b[160];
    if (h != hero) { hero = h; lv_label_set_text(title, h ? "Now playing" : APP[1].name); lv_obj_set_style_text_font(title, fnt(h ? F_BIG : F_HUGE, true), 0); }
    if (h) { mus_home(b, sizeof b); const char *s = mus_playing() ? "Now playing" : "Paused"; if (strcmp(lv_label_get_text(title), s)) lv_label_set_text(title, s); } else mus_line(b, sizeof b);
    if (strcmp(lv_label_get_text(line_), b)) lv_label_set_text(line_, b);
}
static void wx_line(void) { char b[96]; wx_home(b, sizeof b); if (strcmp(lv_label_get_text(line_), b)) lv_label_set_text(line_, b); }
static void show_hero(int i)
{
    shown = i;
    lv_obj_t *all[] = { title, line_, open_ };
    lv_label_set_text(name_, APP[i].name);
    lv_label_set_text(title, APP[i].name); hero = false; lv_obj_set_style_text_font(title, fnt(F_HUGE, true), 0);
    lv_label_set_text(line_, APP[i].line);
    if (i == 1) music_line(); else mus_hero_show(false);
    if (i == 3) wx_line();
    lv_obj_set_flag(open_, LV_OBJ_FLAG_HIDDEN, i > 1 && i != 3);
    lv_obj_set_flag(cards, LV_OBJ_FLAG_HIDDEN, i != 0);
    anim(name_, a_opa, 0, 255, 260, 60, NULL);
    anim(name_, a_tx, -10, 0, 320, 60, NULL);
    for (int k = 0; k < 3; k++) {
        anim(all[k], a_ty, 20, 0, 460, 50 + k * 55, NULL);
        anim(all[k], a_opa, 0, 255, 320, 50 + k * 55, NULL);
        anim(card[k], a_tx, 54, 0, 520, 90 + k * 70, NULL);
        anim(card[k], a_opa, 0, 255, 340, 90 + k * 70, NULL);
    }
    if (i == 0) card_vals();
}
static void art_done(lv_anim_t *a) { (void)a; lv_image_set_src(art_a, lv_image_get_src(art_b)); lv_obj_add_flag(art_b, LV_OBJ_FLAG_HIDDEN); }
static void a_iopa(void *o, int32_t v) { lv_obj_set_style_image_opa(o, v, 0); }
static void art_go(lv_timer_t *t)
{
    (void)t;
    art_t = NULL;
    const lv_image_dsc_t *n = &art_img[T.night][focus];
    if (!lv_obj_has_flag(art_b, LV_OBJ_FLAG_HIDDEN)) { lv_anim_delete(art_b, NULL); lv_image_set_src(art_a, lv_image_get_src(art_b)); }
    if (lv_image_get_src(art_a) == n) { lv_obj_add_flag(art_b, LV_OBJ_FLAG_HIDDEN); return; }
    lv_image_set_src(art_b, n);
    lv_obj_remove_flag(art_b, LV_OBJ_FLAG_HIDDEN);
    anim(art_b, a_iopa, 0, 255, 480, 0, art_done);
    anim(art_b, a_x, -6, -28, 620, 0, NULL);
}
static void set_focus(int i)
{
    i = LV_CLAMP(0, i, NAPP - 1);
    if (i == focus && shown == i) return;
    focus = i;
    show_hero(i);
    if (art_t) lv_timer_delete(art_t);
    art_t = lv_timer_create(art_go, 90, NULL);
    lv_timer_set_repeat_count(art_t, 1);
}
static void settle(int i)
{
    i = LV_CLAMP(0, i, NAPP - 1);
    lv_anim_delete(&pos, a_pos);
    anim(&pos, a_pos, pos, i * 1000, 420, 0, NULL);
    set_focus(i);
}
static void launch(void)
{
    if (focus == 0) page_open(&PG_SETTINGS);
    else if (focus == 1) page_open(&PG_MUSIC);
    else if (focus == 3) page_open(&PG_WEATHER);
    else { char b[64]; snprintf(b, sizeof b, "%s is coming in a later version", APP[focus].name); toast(IC_INFO, T.accent, b); }
}
/* ---- one finger drives the whole screen: drag anywhere to move along the row ---- */
static void drag(lv_event_t *e)
{
    static lv_point_t p0; static int s0, lastx; static float v; static uint32_t lt;
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    lv_event_code_t c = lv_event_get_code(e);
    if (c == LV_EVENT_PRESSED) { p0 = p; s0 = pos; moved = 0; v = 0; lastx = p.x; lt = lv_tick_get(); lv_anim_delete(&pos, a_pos); return; }
    if (c == LV_EVENT_PRESSING) {
        int dx = p.x - p0.x;
        if (LV_ABS(dx) > 8) moved = 1;
        uint32_t dt = lv_tick_elaps(lt);
        if (dt >= 8) { v = v * .6f + .4f * (p.x - lastx) / dt; lastx = p.x; lt = lv_tick_get(); }
        if (!moved) return;
        int q = s0 - dx * 1000 / STEP, hi = (NAPP - 1) * 1000;
        if (q < 0) q = q / 3;
        if (q > hi) q = hi + (q - hi) / 3;
        if (q != pos) { pos = q; place(); set_focus((pos + 500) / 1000); }
        return;
    }
    if (moved || c == LV_EVENT_PRESS_LOST) { settle((int)lroundf(pos / 1000.f - v * 1.1f)); return; }
    for (int i = 0; i < NAPP; i++) {
        lv_area_t a; lv_obj_get_coords(tile[i], &a);
        lv_area_increase(&a, GAP / 2, 10);
        if (p.x >= a.x1 && p.x <= a.x2 && p.y >= a.y1 && p.y <= a.y2) { if (i == focus) launch(); else settle(i); return; }
    }
    settle(focus);
}
static void open_cb(lv_event_t *e) { (void)e; if (!moved) launch(); }
static void card_cb(lv_event_t *e)
{
    if (moved) return;
    static const page_t *const C[3][2] = { { &PG_SETTINGS, &PG_NETWORK }, { &PG_SETTINGS, &PG_DISPLAY }, { &PG_SETTINGS, &PG_VERSION } };
    page_deep(C[(intptr_t)lv_event_get_user_data(e)], 2);
}
void home_tile_rect(lv_area_t *a, uint32_t *c) { lv_obj_get_coords(tile[focus], a); *c = APP[focus].a; }

void home_create(void)
{
    lv_obj_t *h = g_home;
    lv_obj_add_flag(h, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(h, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_event_code_t ev[] = { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST };
    for (int i = 0; i < 4; i++) lv_obj_add_event_cb(h, drag, ev[i], NULL);
    art_a = lv_image_create(h); art_b = lv_image_create(h);
    lv_obj_set_pos(art_a, -28, 0);
    lv_obj_add_flag(art_b, LV_OBJ_FLAG_HIDDEN);
    for (int i = NAPP - 1; i >= 0; i--) {
        tile[i] = box(h, 0, Y0, SM, SM);
        bg(tile[i], APP[i].a, 16);
        lv_obj_set_style_bg_grad_color(tile[i], COL(APP[i].b), 0);
        lv_obj_set_style_bg_grad_dir(tile[i], LV_GRAD_DIR_VER, 0);
        icon[i] = lv_image_create(tile[i]);
        lv_image_set_src(icon[i], ICON[i]);
        lv_obj_set_style_image_recolor(icon[i], lv_color_white(), 0); lv_obj_set_style_image_recolor_opa(icon[i], 255, 0);
    }
    ring = box(h, 0, 0, 10, 10);
    lv_obj_set_style_radius(ring, 28, 0); lv_obj_set_style_border_width(ring, 3, 0);
    name_ = txt(h, "", fnt(F_SUB, false), 0);
    title = txt(h, "", fnt(F_HUGE, true), 0);
    line_ = txt(h, "", fnt(F_BODY, false), 0);
    open_ = box(h, X0, 400, 190, 54);
    lv_obj_t *l = txt(open_, "Open", fnt(F_BODY, true), 0); lv_obj_center(l);
    tap(open_, open_cb, NULL);
    lv_obj_add_flag(open_, LV_OBJ_FLAG_EVENT_BUBBLE);
    mus_hero(h, 614, 296, open_cb);
    cards = box(h, 344, 304, 420, 152);
    lv_obj_add_flag(cards, LV_OBJ_FLAG_EVENT_BUBBLE);
    static const char *const CI[] = { IC_WIFI_HIGH, IC_SUN, IC_SHIELD_CHECK }, *const CT[] = { "Network", "Display", "Version" };
    for (int i = 0; i < 3; i++) {
        lv_obj_t *c = card[i] = box(cards, i * 142, 0, 130, 150);
        lv_obj_set_style_pad_all(c, 14, 0);
        tap(c, card_cb, (void *)(intptr_t)i);
        lv_obj_add_flag(c, LV_OBJ_FLAG_EVENT_BUBBLE);
        txt(c, CI[i], &ic32, 0);
        lv_obj_t *t = txt(c, CT[i], fnt(F_BODY, true), 0); lv_obj_align(t, LV_ALIGN_BOTTOM_LEFT, 0, -24);
        val[i] = txt(c, "", fnt(F_CAP, false), 0); lv_obj_align(val[i], LV_ALIGN_BOTTOM_LEFT, 0, 0);
        lv_obj_set_width(val[i], 104); lv_label_set_long_mode(val[i], LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(val[i], lv_font_get_line_height(fnt(F_CAP, false)));
    }
    home_restyle();
    place();
}
void home_restyle(void)
{
    uint32_t w = T.night ? 0xFFFFFF : 0x111828;
    lv_obj_set_style_border_color(ring, COL(w), 0);
    lv_obj_set_style_text_color(name_, COL(w), 0); lv_obj_set_style_text_font(name_, fnt(F_SUB, false), 0);
    lv_obj_set_pos(name_, X0 + BIG + GAP + 4, Y0 + SM + 10);
    lv_obj_set_style_text_color(title, COL(w), 0); lv_obj_set_style_text_font(title, fnt(hero ? F_BIG : F_HUGE, true), 0);
    lv_obj_set_pos(title, X0, 296 - lv_font_get_line_height(fnt(F_HUGE, true)));
    lv_obj_set_style_text_color(line_, COL(cfg.contrast == 2 ? w : T.night ? 0xC3CDE2 : 0x3C475C), 0); lv_obj_set_style_text_font(line_, fnt(F_BODY, false), 0);
    lv_obj_set_width(line_, 280); lv_obj_set_pos(line_, X0, 304);
    lv_obj_t *l = lv_obj_get_child(open_, 0);
    bg(open_, w, 27);
    lv_obj_set_style_bg_color(open_, COL(T.accent), LV_STATE_PRESSED);
    lv_obj_set_style_text_color(l, COL(T.night ? 0x0B1020 : 0xFFFFFF), 0); lv_obj_set_style_text_font(l, fnt(F_BODY, true), 0);
    for (int i = 0; i < 3; i++) {
        lv_obj_t *c = card[i];
        bg(c, T.card, 20);
        lv_obj_set_style_bg_opa(c, T.night ? 190 : 205, 0);
        lv_obj_set_style_bg_color(c, COL(T.accent), LV_STATE_PRESSED);
        lv_obj_set_style_text_color(lv_obj_get_child(c, 0), COL(T.accent), 0);
        lv_obj_set_style_text_color(lv_obj_get_child(c, 1), COL(T.text), 0); lv_obj_set_style_text_font(lv_obj_get_child(c, 1), fnt(LV_MIN(F_BODY, F_BODY + 2 - cfg.text_size), true), 0);
        lv_obj_set_style_text_color(val[i], COL(T.text2), 0);
    }
    card_vals();
}
void home_art_theme(void) { lv_anim_delete(art_b, NULL); lv_obj_add_flag(art_b, LV_OBJ_FLAG_HIDDEN); lv_image_set_src(art_a, &art_img[T.night][focus]); }
void home_tick(void) { static int n; if (++n % 4) return; if (focus == 0) card_vals(); else if (focus == 1) music_line(); else if (focus == 3) wx_line(); }
void home_enter(void)
{
    home_art_theme();
    pos = focus * 1000; place(); shown = -1; set_focus(focus);
    for (int i = 0; i < NAPP; i++) { anim(tile[i], a_tx, 260 + i * 60, 0, 900, 80 + i * 55, NULL); anim(tile[i], a_opa, 0, 255, 420, 80 + i * 55, NULL); }
    anim(ring, a_opa, 0, 255, 500, 800, NULL);
}
