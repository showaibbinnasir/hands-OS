// Status bar plus the half-height panel that follows the finger down.
#include "ui.h"
#include "../music.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define PH0 252                            // height without and with the music card
#define PH1 414
static int PH = PH0;
static lv_obj_t *mcard;
static lv_obj_t *scrim, *panel, *bar, *b_time, *b_date, *b_icons, *grab, *p_time, *p_date, *q[4], *q_ic[4], *q_t[4], *q_s[4], *sl, *sl_ic, *sl_v, *sv, *sv_ic, *sv_v;
static int py = -PH0;                      // panel top: -PH closed, 0 open
static const char *DN[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" }, *DL[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char *MN[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static const char *ML[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };

static void put(int32_t v)
{
    py = v;
    lv_obj_set_y(panel, v);
    bool vis = v > -PH;
    if (vis == lv_obj_has_flag(panel, LV_OBJ_FLAG_HIDDEN)) { lv_obj_set_flag(panel, LV_OBJ_FLAG_HIDDEN, !vis); lv_obj_set_flag(scrim, LV_OBJ_FLAG_HIDDEN, !vis); }
    int o = (PH + LV_MIN(v, 0)) * 8 / PH * 18;         // few distinct steps keeps the slide light
    if (lv_obj_get_style_bg_opa(scrim, 0) != o) lv_obj_set_style_bg_opa(scrim, o, 0);
    lv_obj_set_style_opa(bar, LV_CLAMP(0, 255 - (v + PH) * 3, 255), 0);
}
static void a_put(void *x, int32_t v) { (void)x; put(v); }
static void go(bool open)
{
    lv_anim_delete(&py, a_put);
    anim(&py, a_put, py, open ? 0 : -PH, open ? 420 : 320, 0, NULL);
}
bool panel_open(void) { return py > -PH; }
static void fit(void)                      // only while it is out of sight
{
    int h = mus_has() ? PH1 : PH0;
    if (h == PH || py > -PH) return;
    PH = h; py = -PH;
    lv_obj_set_height(panel, PH - 6); lv_obj_set_y(panel, py);
    lv_obj_set_flag(mcard, LV_OBJ_FLAG_HIDDEN, h == PH0);
}
void panel_close(void) { if (py > -PH) go(false); }
static void drag(lv_event_t *e)
{
    static int y0, s0, ly, moved; static float v; static uint32_t lt;
    bool from_bar = lv_event_get_user_data(e) != NULL;
    lv_point_t p; lv_indev_get_point(lv_indev_active(), &p);
    lv_event_code_t c = lv_event_get_code(e);
    if (c == LV_EVENT_PRESSED) { y0 = ly = p.y; s0 = py; v = 0; moved = 0; lt = lv_tick_get(); lv_anim_delete(&py, a_put); kbd_close(); return; }
    if (c == LV_EVENT_PRESSING) {
        uint32_t dt = lv_tick_elaps(lt);
        if (dt >= 8) { v = v * .5f + .5f * (p.y - ly) / dt; ly = p.y; lt = lv_tick_get(); }
        if (LV_ABS(p.y - y0) > 5) moved = 1;
        if (!moved) return;
        int t = from_bar ? s0 + (p.y - y0) + (s0 <= -PH ? 24 : 0) : s0 + p.y - y0;
        if (t > 0) t = t / 5;
        put(LV_CLAMP(-PH, t, 40));
        return;
    }
    if (!moved) go(from_bar && s0 <= -PH);
    else go(v > .25f || (v > -.25f && py > -PH / 2));
}
static void hook(lv_obj_t *o, void *u)
{
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_event_code_t ev[] = { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST };
    for (int i = 0; i < 4; i++) lv_obj_add_event_cb(o, drag, ev[i], u);
}
static void clock_text(char *b, size_t n, const struct tm *t)
{
    int h = t->tm_hour;
    if (!cfg.h24) h = h % 12 ? h % 12 : 12;
    snprintf(b, n, cfg.h24 ? "%02d:%02d" : "%d:%02d", h, t->tm_min);
}
static void quick(lv_event_t *e)
{
    static wifi_info_t w; static bt_info_t b;
    switch ((intptr_t)lv_event_get_user_data(e)) {
    case 0: plat_wifi_get(&w); plat_wifi_enable(w.state == NET_OFF || w.state == NET_UNAVAILABLE); break;
    case 1: plat_bt_get(&b); plat_bt_enable(b.state == NET_OFF || b.state == NET_UNAVAILABLE); break;
    case 2: cfg.mode = T.night ? MODE_DAY : MODE_NIGHT; plat_cfg_save(); ui_refresh_all(); break;
    case 3: panel_close(); if (!page_any()) page_open(&PG_SETTINGS); break;
    }
    panel_tick();
}
static void sl_look(lv_obj_t *s, lv_obj_t *i, lv_obj_t *v);
static void bright(lv_event_t *e)
{
    cfg.brightness = lv_slider_get_value(sl);
    plat_brightness(cfg.brightness);
    char b[8]; snprintf(b, sizeof b, "%d%%", cfg.brightness); lv_label_set_text(sl_v, b); sl_look(sl, sl_ic, sl_v);
    if (lv_event_get_code(e) == LV_EVENT_RELEASED) plat_cfg_save();
}
static const char *vol_icon(void) { return !cfg.volume ? IC_SPEAKER_X : cfg.volume < 50 ? IC_SPEAKER_LOW : IC_SPEAKER_HIGH; }
static void set_text(lv_obj_t *l, const char *s) { if (strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }
static void loud(lv_event_t *e)
{
    cfg.volume = lv_slider_get_value(sv);
    plat_music_volume(cfg.volume);
    char b[8]; snprintf(b, sizeof b, "%d%%", cfg.volume); set_text(sv_v, b); set_text(sv_ic, vol_icon()); sl_look(sv, sv_ic, sv_v);
    if (lv_event_get_code(e) == LV_EVENT_RELEASED) plat_cfg_save();
}
static lv_obj_t *slider(int x, int lo, lv_event_cb_t cb, const char *ic, lv_obj_t **i, lv_obj_t **v)
{
    lv_obj_t *s = lv_slider_create(panel);
    lv_obj_remove_style_all(s);
    lv_obj_set_pos(s, x, 164); lv_obj_set_size(s, 356, 46);
    lv_slider_set_range(s, lo, 100);
    lv_obj_set_style_radius(s, 18, LV_PART_MAIN); lv_obj_set_style_radius(s, 18, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s, 255, LV_PART_MAIN); lv_obj_set_style_bg_opa(s, 255, LV_PART_INDICATOR);
    lv_obj_add_event_cb(s, cb, LV_EVENT_VALUE_CHANGED, NULL); lv_obj_add_event_cb(s, cb, LV_EVENT_RELEASED, NULL);
    *i = txt(s, ic, &ic24, 0); lv_obj_align(*i, LV_ALIGN_LEFT_MID, 14, 0);
    *v = txt(s, "", fnt(F_BODY, true), 0); lv_obj_align(*v, LV_ALIGN_RIGHT_MID, -18, 0);
    return s;
}
static void sl_look(lv_obj_t *s, lv_obj_t *i, lv_obj_t *v)       // the words sit on the bar when it is full and on the track when it isn't
{
    int k = lv_slider_get_value(s);
    lv_obj_set_style_text_color(i, COL(k > 14 ? (T.night ? 0x55617A : 0xFFFFFF) : T.text2), 0);
    lv_obj_set_style_text_color(v, COL(k > 86 ? (T.night ? 0x55617A : 0xFFFFFF) : T.text2), 0);
}
static void qset(int i, bool on, const char *ic, const char *s)
{
    lv_color_t c = COL(on ? T.accent : T.night ? 0x222A3E : 0xE4E9F1);
    if (!lv_color_eq(c, lv_obj_get_style_bg_color(q[i], 0))) lv_obj_set_style_bg_color(q[i], c, 0);
    uint32_t f = on ? T.on_accent : T.text;
    lv_obj_set_style_text_color(q_ic[i], COL(f), 0); lv_obj_set_style_text_color(q_t[i], COL(f), 0); lv_obj_set_style_text_color(q_s[i], COL(on ? f : T.text2), 0);
    set_text(q_ic[i], ic); set_text(q_s[i], s);
}
void panel_tick(void)
{
    static wifi_info_t w; static bt_info_t b;
    static int n; static char last[64];
    fit();
    struct tm t; char s[48], d[64] = "", ic[64];
    if (n++ % 2) return;
    plat_wifi_get(&w); plat_bt_get(&b);
    if (plat_time(&t)) { clock_text(s, sizeof s, &t); snprintf(d, sizeof d, "%s %d %s", DN[t.tm_wday], t.tm_mday, MN[t.tm_mon]); }
    else { strcpy(s, "--:--"); strcpy(d, "Clock sets over Wi-Fi"); }
    set_text(b_time, s); set_text(b_date, d);
    int nc = 0;
    for (int i = 0; i < b.n; i++) nc += b.dev[i].connected;
    snprintf(ic, sizeof ic, "%s%s%s%s", mus_playing() ? IC_WAVEFORM : "", b.state == NET_ON ? (nc ? IC_BLUETOOTH_CONNECTED : IC_BLUETOOTH) : "",
             w.state == NET_CONNECTED ? wifi_icon(w.rssi) : w.state == NET_CONNECTING ? IC_WIFI_LOW : IC_WIFI_SLASH, IC_LIGHTNING);
    if (strcmp(last, ic)) { strcpy(last, ic); lv_label_set_text(b_icons, ic); lv_obj_align(b_icons, LV_ALIGN_RIGHT_MID, -20, 0); }
    lv_obj_align_to(b_date, b_time, LV_ALIGN_OUT_RIGHT_MID, 12, 0);
    if (py <= -PH) return;
    set_text(p_time, s);
    if (plat_time(&t)) snprintf(d, sizeof d, "%s, %d %s", DL[t.tm_wday], t.tm_mday, ML[t.tm_mon]);
    set_text(p_date, d);
    qset(0, w.state != NET_OFF && w.state != NET_UNAVAILABLE, w.state == NET_OFF ? IC_WIFI_SLASH : IC_WIFI_HIGH,
         w.state == NET_CONNECTED ? w.ssid : w.state == NET_CONNECTING ? "Connecting" : w.state == NET_OFF ? "Off" : w.state == NET_UNAVAILABLE ? "Unavailable" : "Not connected");
    qset(1, b.state == NET_ON || b.state == NET_STARTING, b.state == NET_ON ? IC_BLUETOOTH : IC_BLUETOOTH_SLASH, b.state == NET_ON ? (nc ? "Connected" : "On") : b.state == NET_STARTING ? "Starting" : b.state == NET_UNAVAILABLE ? "Unavailable" : "Off");
    qset(2, T.night, T.night ? IC_MOON : IC_SUN, T.night ? "On" : "Off");
    qset(3, false, IC_GEAR_SIX, "All options");
    if (!lv_obj_has_state(sl, LV_STATE_PRESSED) && lv_slider_get_value(sl) != cfg.brightness) { lv_slider_set_value(sl, cfg.brightness, LV_ANIM_OFF); }
    snprintf(s, sizeof s, "%d%%", cfg.brightness); set_text(sl_v, s);
    if (!lv_obj_has_state(sv, LV_STATE_PRESSED) && lv_slider_get_value(sv) != cfg.volume) lv_slider_set_value(sv, cfg.volume, LV_ANIM_OFF);
    snprintf(s, sizeof s, "%d%%", cfg.volume); set_text(sv_v, s); set_text(sv_ic, vol_icon());
    sl_look(sl, sl_ic, sl_v); sl_look(sv, sv_ic, sv_v);
}
void bar_style(void)
{
    if (!bar) return;
    bool light = T.night || page_dark() || home_dark();
    uint32_t w = light ? 0xFFFFFF : 0x111828;
    lv_obj_set_style_text_color(b_time, COL(w), 0); lv_obj_set_style_text_color(b_icons, COL(w), 0);
    lv_obj_set_style_text_color(b_date, COL(cfg.contrast == 2 ? w : light ? 0xB9C3D8 : 0x465066), 0);
}
void panel_restyle(void)
{
    bg(panel, T.panel, 26);
    lv_obj_set_style_bg_color(grab, COL(T.text2), 0);
    lv_obj_set_style_text_color(p_time, COL(T.text), 0); lv_obj_set_style_text_color(p_date, COL(T.text2), 0);
    lv_obj_set_style_text_font(p_date, fnt(F_BODY, false), 0);
    bar_style();
    for (int i = 0; i < 4; i++) { lv_obj_set_style_text_font(q_t[i], fnt(LV_MIN(F_BODY, F_BODY + 2 - cfg.text_size), true), 0); }
    lv_obj_t *q2[] = { sl, sv };
    for (int i = 0; i < 2; i++) {
        lv_obj_set_style_bg_color(q2[i], COL(T.night ? 0x222A3E : 0xDCE2EC), LV_PART_MAIN);
        lv_obj_set_style_bg_color(q2[i], COL(T.night ? 0xF2F5FB : T.accent), LV_PART_INDICATOR);
    }
    panel_tick(); panel_tick();
}
void bar_show(bool on)
{
    lv_obj_set_flag(bar, LV_OBJ_FLAG_HIDDEN, !on);
    if (on) { anim(bar, a_y, -BAR_H, 0, 600, 200, NULL); }
}
void panel_create(void)
{
    lv_obj_t *top = lv_layer_top();
    lv_obj_remove_flag(top, LV_OBJ_FLAG_SCROLLABLE); lv_obj_remove_flag(lv_layer_sys(), LV_OBJ_FLAG_SCROLLABLE);     // or a swipe drags hidden things into view
    bar = box(top, 0, 0, SW, BAR_H);
    hook(bar, (void *)1);
    lv_obj_set_ext_click_area(bar, 2);
    b_time = txt(bar, "--:--", fnt(F_BODY, true), 0xFFFFFF); lv_obj_align(b_time, LV_ALIGN_LEFT_MID, 20, 0);
    b_date = txt(bar, "", fnt(F_CAP, false), 0xFFFFFF);
    b_icons = txt(bar, "", &ic24, 0xFFFFFF); lv_obj_set_style_text_letter_space(b_icons, 10, 0);
    scrim = box(top, 0, 0, SW, SH);
    lv_obj_set_style_bg_color(scrim, lv_color_black(), 0); lv_obj_set_style_bg_opa(scrim, 0, 0);
    hook(scrim, NULL);
    lv_obj_add_flag(scrim, LV_OBJ_FLAG_HIDDEN);
    panel = box(top, 12, -PH, SW - 24, PH - 6);
    hook(panel, NULL);
    lv_obj_add_flag(panel, LV_OBJ_FLAG_HIDDEN);
    p_time = txt(panel, "--:--", fnt(F_BIG, false), 0); lv_obj_set_pos(p_time, 26, 14);
    p_date = txt(panel, "", fnt(F_BODY, false), 0); lv_obj_align(p_date, LV_ALIGN_TOP_RIGHT, -26, 28);
    static const char *N[] = { "Wi-Fi", "Bluetooth", "Night mode", "Settings" };
    for (int i = 0; i < 4; i++) {
        q[i] = box(panel, 22 + i * 184, 72, 172, 78);
        bg(q[i], 0, 20);
        lv_obj_set_style_opa(q[i], 170, LV_STATE_PRESSED);
        q_ic[i] = txt(q[i], IC_WIFI_HIGH, &ic24, 0); lv_obj_align(q_ic[i], LV_ALIGN_LEFT_MID, 16, 0);
        q_t[i] = txt(q[i], N[i], fnt(F_BODY, true), 0); lv_obj_align(q_t[i], LV_ALIGN_LEFT_MID, 52, -12);
        q_s[i] = txt(q[i], "", fnt(0, false), 0); lv_obj_align(q_s[i], LV_ALIGN_LEFT_MID, 52, 13);
        lv_obj_set_width(q_s[i], 112); lv_label_set_long_mode(q_s[i], LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(q_s[i], 19);
        tap(q[i], quick, (void *)(intptr_t)i);
    }
    sl = slider(22, 5, bright, IC_SUN, &sl_ic, &sl_v); sv = slider(390, 0, loud, vol_icon(), &sv_ic, &sv_v);
    lv_slider_set_value(sl, cfg.brightness, LV_ANIM_OFF);
    mcard = mus_card(panel, 22, 226, SW - 24 - 44);
    lv_obj_add_flag(mcard, LV_OBJ_FLAG_HIDDEN);
    grab = box(panel, 0, 0, 56, 5); bg(grab, 0, 3); lv_obj_align(grab, LV_ALIGN_BOTTOM_MID, 0, -12);
    panel_restyle();
}
