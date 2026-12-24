// Weather: a living scene with the forecast on glass in front of it, and the page for choosing places.
#include "ui.h"
#include "../weather/wx.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
LV_FONT_DECLARE(temp_112)
#define SOFT 0xDCE5F4
#define NDROP 14
static wx_t W; static uint32_t w_rev = ~0u; static bool wide_icons;
static lv_obj_t *pg, *pic, *l_place, *l_temp, *l_cond, *l_line, *b_live, *b_snd, *strip, *list, *tabs[2], *l_src, *stat_[5], *side, *retry, *drop[NDROP];
static lv_image_dsc_t pd[2], ico[12], dd[3]; static int pi_;
static int tab, sel = -1, demo = -1;                 // sel: the hour or day being looked at; demo: a scene picked by hand
static float d_y[NDROP], d_v[NDROP], d_t[NDROP]; static uint8_t d_k[NDROP]; static look_t look; static bool look_new;
static const struct { const char *name; uint8_t code, day, cloud; float low, wind; int8_t t; } DEMO[] = {
    { "Sunny", 0, 1, 0, 0, 9, 24 }, { "Sunset", 1, 1, 20, 1, 6, 19 }, { "Partly cloudy", 2, 1, 50, 0, 14, 17 }, { "Clear night", 0, 0, 0, 0, 5, 9 }, { "Cloudy night", 3, 0, 85, 0, 12, 7 },
    { "Rain", 63, 1, 100, 0, 18, 11 }, { "Thunderstorm", 95, 0, 100, 0, 34, 13 }, { "Snow", 75, 1, 100, 0, 10, -2 }, { "Fog", 45, 1, 90, 0, 3, 4 } };
#define ND ((int)(sizeof DEMO / sizeof *DEMO))
static const char *const DAY_[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };

static void set_text(lv_obj_t *l, const char *s) { if (strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }
static const char *deg(float c)                       // a few at once may be in use
{
    static char b[6][12]; static int k; k = (k + 1) % 6;
    int v = lroundf(cfg.wx_f ? c * 1.8f + 32 : c);
    snprintf(b[k], sizeof b[k], "%s%d\xC2\xB0", v < 0 ? "\xE2\x80\x93" : "", abs(v));
    return b[k];
}
static void hm(char *b, size_t n, int m)
{
    if (m < 0) { snprintf(b, n, "\xE2\x80\x93"); return; }
    int h = m / 60; if (cfg.h24) snprintf(b, n, "%02d:%02d", h, m % 60); else snprintf(b, n, "%d:%02d %s", h % 12 ? h % 12 : 12, m % 60, h < 12 ? "am" : "pm");
}
bool wx_home(char *b, size_t n)                       // one line for the home screen
{
    wx_t *w = lv_malloc(sizeof *w); if (!w) return false;
    plat_wx_get(w); bool have = w->have;
    if (have) snprintf(b, n, "%s  %s\n%s", deg(w->t), wx_text(w->code, w->day), w->place);
    else snprintf(b, n, "%s", w->state == WX_LOADING ? "Getting the forecast" : "Forecast for anywhere");
    lv_free(w);
    return have;
}
static void image(lv_image_dsc_t *d, lv_color_format_t cf, int w, int h, int stride, const void *p) { *d = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = cf, .w = w, .h = h, .stride = stride }, .data_size = stride * h, .data = p }; }

/* ------------------------------------------------ drops running over the glass in front of the words */
static void drops_init(void)
{
    static const int S[3] = { 13, 19, 27 };
    for (int k = 0; k < 3; k++) {
        if (dd[k].data) continue;
        int w = S[k], h = w * 5 / 4; uint32_t *p = lv_malloc(w * h * 4); if (!p) return;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            float u = (x + .5f) / w * 2 - 1, v = (y + .5f) / h * 2 - 1; if (v < 0) u *= 1 - .20f * v;
            float r = sqrtf(u * u + v * v), e = LV_CLAMP(0.f, (1 - r) * w * .5f, 1.f), a = .16f + .44f * r * r * r, c = v * .5f + .5f;
            float hx = u + .34f, hy = v + .44f, s = LV_CLAMP(0.f, 1.25f - (hx * hx + hy * hy) * 14, 1.f), l = LV_CLAMP(0.f, (v - .25f) * 1.1f, 1.f) * (1 - r) * 2.4f;
            float al = a + s * .9f + l * .5f; if (al > .95f) al = .95f; int g = LV_CLAMP(0, (int)(255 * (c * c * .85f + s + l * .6f)), 255);
            p[y * w + x] = (uint32_t)(al * e * 255) << 24 | g << 16 | g << 8 | LV_MIN(255, g + 14);
        }
        image(&dd[k], LV_COLOR_FORMAT_ARGB8888, w, h, w * 4, p);
    }
}
static void drop_new(int i, bool first)
{
    int k = d_k[i] = rand() % 3 == 0 ? 2 : rand() % 2; if (!dd[k].data) return;
    d_y[i] = first ? 44 + rand() % 410 : 40 + rand() % 260; d_v[i] = 0; d_t[i] = .5f + rand() % 700 / 100.f;
    lv_image_set_src(drop[i], &dd[k]); lv_obj_set_pos(drop[i], rand() % (SW - 30), d_y[i]);
    lv_obj_remove_flag(drop[i], LV_OBJ_FLAG_HIDDEN);
}
static void drops(float dt)
{
    int n = look.rain > .05f ? 4 + look.rain * (NDROP - 4) : 0;
    for (int i = 0; i < NDROP; i++) {
        bool on = !lv_obj_has_flag(drop[i], LV_OBJ_FLAG_HIDDEN);
        if (!on) { if (i < n && rand() % 12 == 0) drop_new(i, true); continue; }
        if (i >= n && d_t[i] > .4f) d_t[i] = .4f;
        if ((d_t[i] -= dt) > 0) continue;
        if (d_k[i] < 2 && d_v[i] == 0) { lv_obj_add_flag(drop[i], LV_OBJ_FLAG_HIDDEN); continue; }      // small ones just dry
        d_v[i] += ((sinf(d_y[i] * .07f) > -.2f ? 230 : 40) - d_v[i]) * LV_MIN(1.f, dt * 3); d_y[i] += d_v[i] * dt;
        if (d_y[i] > SH) lv_obj_add_flag(drop[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_set_y(drop[i], d_y[i]);
    }
}
/* ------------------------------------------------ what is being shown */
static void choose(bool now)
{
    float ph = wx_moon(time(NULL));
    if (demo >= 0) { wx_look(&look, DEMO[demo].code, DEMO[demo].day, DEMO[demo].cloud, DEMO[demo].wind, DEMO[demo].low, demo == 3 ? .5f : .40f); }
    else if (!W.have) { struct tm t; bool d = plat_time(&t) && t.tm_hour >= 7 && t.tm_hour < 18; wx_look(&look, 1, d, 10, 5, 0, ph); }
    else if (sel < 0) { wx_day_t *d = &W.days[0]; wx_look(&look, W.code, W.day, W.cloud, W.wind, W.nd ? wx_low_sun(W.now, d->rise, d->set) : 0, ph); }
    else if (tab) wx_look(&look, W.days[sel].code, true, 85, W.wind, 0, ph);
    else { wx_hour_t *h = &W.hour[sel]; wx_day_t *d = &W.days[h->today]; wx_look(&look, h->code, h->day, 85, W.wind, wx_low_sun(h->hour * 60, d->rise, d->set), ph); }
    look_new = true;
    scene_ask(&look, now);
}
static void sound(bool on)
{
    static bool was;
    if (!on || cfg.wx_quiet) { if (was) amb_set(NULL); was = false; return; }
    if (was && !look_new) return;
    was = true; look_new = false;
    bool calm = look.rain < .05f && look.snow < .05f;
    amb_t a = { .rain = look.rain, .wind = look.snow > 0 ? .35f : look.wind * .8f, .night = calm && look.night && look.fog < .5f, .birds = calm && !look.night && look.fog < .5f, .snow = look.snow,
        .music = look.storm > 0 ? .45f : 1, .mood = look.storm > 0 ? 3 : look.rain > 0 ? 2 : look.night || look.snow > 0 || look.fog > 0 ? 1 : 0 };
    amb_set(&a);
}
static void words(bool animate)
{
    char b[96], c[16];
    bool data = W.have || demo >= 0;
    set_text(l_place, demo >= 0 ? "Preview" : sel < 0 ? (W.have ? W.place : "Weather") : tab ? (sel ? DAY_[W.days[sel].wday] : "Today") : (hm(c, sizeof c, W.hour[sel].hour * 60), c));
    float t = demo >= 0 ? DEMO[demo].t : sel < 0 ? W.t : tab ? W.days[sel].hi : W.hour[sel].t;
    set_text(l_temp, data ? deg(t) : W.state == WX_ERROR ? "" : "\xE2\x80\x93");
    int code = demo >= 0 ? DEMO[demo].code : sel < 0 ? W.code : tab ? W.days[sel].code : W.hour[sel].code; bool day = demo >= 0 ? DEMO[demo].day : sel < 0 ? W.day : tab ? true : W.hour[sel].day;
    set_text(l_cond, demo >= 0 ? DEMO[demo].name : W.have ? wx_text(code, day) : W.state == WX_ERROR ? W.err : "Getting the forecast");
    int di = sel >= 0 ? (tab ? sel : W.hour[sel].today) : 0;
    b[0] = 0; if (demo < 0 && W.have && W.nd) snprintf(b, sizeof b, "High %s   Low %s", deg(W.days[di].hi), deg(W.days[di].lo));
    set_text(l_line, b);
    lv_obj_set_flag(retry, LV_OBJ_FLAG_HIDDEN, data || W.state != WX_ERROR);
    lv_obj_set_flag(side, LV_OBJ_FLAG_HIDDEN, demo >= 0 || !W.have);
    { int y = 104, k = 0; for (int i = 0; i < 5; i++) if (sel < 0 || i >= 3) lv_obj_set_y(stat_[i], 9 + 36 * k++); lv_obj_set_pos(side, 548, y); lv_obj_set_height(side, 14 + 36 * k); }
    lv_obj_set_flag(b_live, LV_OBJ_FLAG_HIDDEN, demo < 0 && sel < 0);
    for (int i = 0; i < 5; i++) {
        lv_obj_t *v = lv_obj_get_child(stat_[i], 2); wx_day_t *d = &W.days[di];
        if (i == 0) snprintf(b, sizeof b, "%s", deg(W.feels));
        if (i == 1) snprintf(b, sizeof b, "%d%%", W.hum);
        if (i == 2) { if (cfg.wx_f) snprintf(b, sizeof b, "%d mph", (int)lroundf(W.wind * .6214f)); else snprintf(b, sizeof b, "%d km/h", (int)lroundf(W.wind)); }
        if (i == 3) snprintf(b, sizeof b, "%d%%", W.nd ? d->rain : 0);
        if (i == 4) { bool up = W.nd && W.now >= d->rise && W.now < d->set; int next = !up && W.now >= d->set && W.nd > 1 && !di ? 1 : di; hm(b, sizeof b, up && sel < 0 ? d->set : W.days[next].rise); set_text(lv_obj_get_child(stat_[4], 1), up && sel < 0 ? "Sunset" : "Sunrise"); }
        set_text(v, W.have ? b : "\xE2\x80\x93");
        lv_obj_set_flag(stat_[i], LV_OBJ_FLAG_HIDDEN, demo >= 0 || !W.have || (sel >= 0 && i < 3));
    }
    if (animate && !cfg.reduce_motion) { lv_obj_t *q[] = { l_place, l_temp, l_cond, l_line }; for (int i = 0; i < 4; i++) { anim(q[i], a_ty, 18, 0, 420, i * 40, NULL); anim(q[i], a_opa, 0, 255, 300, i * 40, NULL); } }
}
static void mark(void)
{
    for (int i = 0; i < 2; i++) { lv_obj_set_style_bg_opa(tabs[i], tab == i ? 60 : 0, 0); lv_obj_set_style_text_color(lv_obj_get_child(tabs[i], 0), COL(tab == i ? 0xFFFFFF : SOFT), 0); }
    for (uint32_t i = 0; i < lv_obj_get_child_count(list); i++) lv_obj_set_style_bg_opa(lv_obj_get_child(list, i), (int)i == sel && demo < 0 ? 62 : 0, 0);
}
static void live(lv_event_t *e) { (void)e; sel = demo = -1; words(true); mark(); choose(false); }
static void pick(lv_event_t *e)
{
    int i = (intptr_t)lv_event_get_user_data(e);
    if ((sel == i && demo < 0) || (!tab && !i)) { live(e); return; }
    demo = -1; sel = i; words(true); mark(); choose(false);
}
static void items(bool animate)
{
    lv_obj_clean(list); lv_obj_scroll_to_x(list, 0, LV_ANIM_OFF);
    int n = !W.have ? 0 : tab ? W.nd : W.nh, wd = tab ? 754 / LV_MAX(n, 1) : 84; char b[24];
    for (int i = 0; i < n; i++) {
        lv_obj_t *c = box(list, i * wd, 0, wd - 4, 112);
        bg(c, 0xFFFFFF, 18); lv_obj_set_style_bg_opa(c, 0, 0); lv_obj_set_style_bg_opa(c, 90, LV_STATE_PRESSED);
        tap(c, pick, (void *)(intptr_t)i);
        if (tab) { if (i) { memcpy(b, DAY_[W.days[i].wday], 3); b[3] = 0; } else strcpy(b, "Today"); }
        else if (!i) strcpy(b, "Now");
        else { int h = W.hour[i].hour; if (cfg.h24) snprintf(b, sizeof b, "%02d:00", h); else snprintf(b, sizeof b, "%d %s", h % 12 ? h % 12 : 12, h < 12 ? "am" : "pm"); }
        lv_obj_t *l = txt(c, b, fnt(0, false), SOFT); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 6);
        int k = tab ? wx_icon(W.days[i].code, true) : wx_icon(W.hour[i].code, W.hour[i].day);
        if (wide_icons && k < 12) { lv_obj_t *m = lv_image_create(c); lv_image_set_src(m, &ico[k]); lv_obj_align(m, LV_ALIGN_TOP_MID, 0, 25); }
        if (tab) snprintf(b, sizeof b, "%s  %s", deg(W.days[i].hi), deg(W.days[i].lo)); else snprintf(b, sizeof b, "%s", deg(W.hour[i].t));
        l = txt(c, b, fnt(LV_MIN(F_BODY, F_BODY + 2 - cfg.text_size), true), 0xFFFFFF); lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, -6);
        if (animate && i < 10 && !cfg.reduce_motion) { anim(c, a_tx, 40, 0, 420, i * 25, NULL); anim(c, a_opa, 0, 255, 300, i * 25, NULL); }
    }
    mark();
}
static void to_tab(lv_event_t *e) { int t = (intptr_t)lv_event_get_user_data(e); if (t == tab) return; tab = t; bool back = sel >= 0; sel = -1; if (back) { words(true); choose(false); } items(true); }
static void do_retry(lv_event_t *e) { (void)e; plat_wx_refresh(); }
static void do_sound(lv_event_t *e) { (void)e; cfg.wx_quiet = !cfg.wx_quiet; look_new = true; plat_cfg_save(); lv_label_set_text(lv_obj_get_child(b_snd, 0), cfg.wx_quiet ? IC_SPEAKER_X : IC_SPEAKER_HIGH); toast(cfg.wx_quiet ? IC_SPEAKER_X : IC_SPEAKER_HIGH, T.accent, cfg.wx_quiet ? "Weather sounds off" : cfg.volume ? "Weather sounds on" : "Weather sounds on, but the volume is at zero"); }
static void to_places(lv_event_t *e) { (void)e; page_open(&PG_PLACES); }
static void spin(lv_event_t *e)
{
    static int x; lv_point_t p; lv_indev_get_point(lv_indev_active(), &p); lv_event_code_t c = lv_event_get_code(e);
    if (c == LV_EVENT_PRESSED) x = p.x; else if (c == LV_EVENT_PRESSING) { if (p.x != x) scene_ask_spin(p.x - x); x = p.x; } else scene_ask_release();
}
static lv_timer_t *beat_t;
static void beat(lv_timer_t *t)
{
    (void)t; static uint32_t last, poll; static int strikes = -1; float near_;
    bool front = pg && page_top(&PG_WEATHER) && !ui_asleep();
    sound(front);
    if (!front) return;
    if (lv_tick_elaps(poll) > 400) {
        poll = lv_tick_get(); wx_t *n = lv_malloc(sizeof *n);
        if (n) { plat_wx_get(n); if (n->rev != w_rev) { bool had = W.have, other = strcmp(W.place, n->place) != 0; W = *n; w_rev = n->rev; if (!W.have || sel >= (tab ? W.nd : W.nh)) sel = -1; words(!had || other); items(!had || other); choose(false); } lv_free(n); }
        char b[48]; snprintf(b, sizeof b, W.have && W.state == WX_ERROR ? "Offline  \xE2\x80\xA2  Open-Meteo.com" : W.have && W.state == WX_LOADING ? "Updating  \xE2\x80\xA2  Open-Meteo.com" : "Weather data by Open-Meteo.com"); set_text(l_src, b);
    }
    if (!wide_icons && wx_icons && wx_icon_n >= 12) { for (int i = 0; i < 12; i++) image(&ico[i], LV_COLOR_FORMAT_ARGB8888, WXI, WXI, wx_icon_n * WXI * 4, wx_icons + i * WXI); wide_icons = true; items(false); }
    const uint16_t *f = plat_scene_frame();
    if (!f) return;
    float dt = LV_MIN(100u, lv_tick_elaps(last)) / 1000.f; last = lv_tick_get();
    bool first = !lv_image_get_src(pic); pi_ = !pi_;
    image(&pd[pi_], LV_COLOR_FORMAT_RGB565, SW, SH, SW * 2, f);
    lv_image_set_src(pic, &pd[pi_]);
    if (first) { lv_obj_remove_flag(pic, LV_OBJ_FLAG_HIDDEN); anim(pic, a_opa, 0, 255, 500, 0, NULL); }
    drops(dt);
    int s = scene_strikes(&near_); if (strikes >= 0 && s != strikes && !cfg.wx_quiet) amb_thunder(near_); strikes = s;
}
static void gone(lv_event_t *e) { if (pg != lv_event_get_target_obj(e)) return; pg = NULL; if (beat_t) lv_timer_delete(beat_t); beat_t = NULL; sound(false); plat_scene_run(false); }
static void left(void) { sel = demo = -1; tab = 0; }
static lv_obj_t *chip(lv_obj_t *p, const char *ic, const char *s, lv_event_cb_t cb)
{
    lv_obj_t *q = box(p, 0, 0, s ? LV_SIZE_CONTENT : 46, 46);
    bg(q, 0x0A1428, 23); lv_obj_set_style_bg_opa(q, 105, 0); lv_obj_set_style_bg_color(q, COL(0xFFFFFF), LV_STATE_PRESSED);
    if (s) { lv_obj_set_style_pad_hor(q, 18, 0); lv_obj_set_style_pad_column(q, 8, 0); lv_obj_set_flex_flow(q, LV_FLEX_FLOW_ROW); lv_obj_set_flex_align(q, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); }
    if (ic) { lv_obj_t *i = txt(q, ic, &ic24, 0xFFFFFF); if (!s) lv_obj_center(i); }
    if (s) txt(q, s, fnt(F_BODY, true), 0xFFFFFF);
    tap(q, cb, NULL);
    return q;
}
static void b_weather(lv_obj_t *b)
{
    pg = b; plat_wx_get(&W); w_rev = W.rev; drops_init();
    if (!W.have || sel >= (tab ? W.nd : W.nh)) sel = -1;
    lv_obj_add_event_cb(b, gone, LV_EVENT_DELETE, NULL);
    pic = lv_image_create(b); lv_obj_add_flag(pic, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *z = box(b, SPX - 125, SPY - 100, 250, 220); lv_obj_add_flag(z, LV_OBJ_FLAG_CLICKABLE);
    lv_event_code_t ev[] = { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST }; for (int i = 0; i < 4; i++) lv_obj_add_event_cb(z, spin, ev[i], NULL);
    l_place = txt(b, "", fnt(F_SUB, true), 0xFFFFFF); lv_obj_set_pos(l_place, 34, 94); lv_obj_set_width(l_place, 250); lv_label_set_long_mode(l_place, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l_place, lv_font_get_line_height(fnt(F_SUB, true)));
    l_temp = txt(b, "", &temp_112, 0xFFFFFF); lv_obj_set_pos(l_temp, 28, 128);
    l_cond = txt(b, "", fnt(F_TITLE, true), 0xFFFFFF); lv_obj_set_pos(l_cond, 34, 244); lv_obj_set_width(l_cond, 262);
    l_line = txt(b, "", fnt(F_BODY, false), SOFT); lv_obj_set_pos(l_line, 34, 244 + lv_font_get_line_height(fnt(F_TITLE, true)));
    static const char *const SI[] = { IC_THERMOMETER_SIMPLE, IC_DROP, IC_WIND, IC_UMBRELLA, IC_SUN_HORIZON }, *const SN[] = { "Feels like", "Humidity", "Wind", "Rain", "Sunrise" };
    side = box(b, 548, 104, 228, 194); bg(side, 0x0A1428, 22); lv_obj_set_style_bg_opa(side, 105, 0);
    for (int i = 0; i < 5; i++) {
        lv_obj_t *r = stat_[i] = box(side, 16, 9 + i * 36, 196, 32), *l;
        l = txt(r, SI[i], &ic24, 0xFFFFFF); lv_obj_align(l, LV_ALIGN_LEFT_MID, 0, 0);
        l = txt(r, SN[i], fnt(F_CAP, false), SOFT); lv_obj_align(l, LV_ALIGN_LEFT_MID, 34, 0);
        l = txt(r, "", fnt(F_CAP, true), 0xFFFFFF); lv_obj_align(l, LV_ALIGN_RIGHT_MID, 0, 0);
    }
    b_snd = chip(b, cfg.wx_quiet ? IC_SPEAKER_X : IC_SPEAKER_HIGH, NULL, do_sound); lv_obj_align(b_snd, LV_ALIGN_TOP_RIGHT, -24, 46);
    lv_obj_t *q = chip(b, IC_MAP_PIN, "Places", to_places); lv_obj_align(q, LV_ALIGN_TOP_RIGHT, -80, 46);
    b_live = chip(b, IC_X, "Back to now", live); lv_obj_align(b_live, LV_ALIGN_TOP_MID, 0, 46);
    retry = pill(b, "Try again", true, do_retry, NULL); lv_obj_set_pos(retry, 34, 152);
    strip = box(b, 12, 314, SW - 24, 154); bg(strip, 0x0A1428, 26); lv_obj_set_style_bg_opa(strip, 112, 0);
    static const char *const TN[] = { "Hourly", "Next days" };
    for (int i = 0; i < 2; i++) {
        tabs[i] = box(strip, i ? 104 : 12, 7, i ? 112 : 88, 30); bg(tabs[i], 0xFFFFFF, 15); lv_obj_set_ext_click_area(tabs[i], 8);
        lv_obj_t *l = txt(tabs[i], TN[i], fnt(0, true), 0xFFFFFF); lv_obj_center(l); tap(tabs[i], to_tab, (void *)(intptr_t)i);
    }
    l_src = txt(strip, "Weather data by Open-Meteo.com", fnt(0, false), 0xB9C6DC); lv_obj_align(l_src, LV_ALIGN_TOP_RIGHT, -18, 13);
    list = box(strip, 11, 38, SW - 46, 114); lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE); lv_obj_set_scroll_dir(list, LV_DIR_HOR); lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
    for (int i = 0; i < NDROP; i++) { drop[i] = lv_image_create(b); lv_obj_add_flag(drop[i], LV_OBJ_FLAG_HIDDEN); }
    words(false); items(false); choose(page_entering);
    if (page_entering && !cfg.reduce_motion) { lv_obj_t *a[] = { l_place, l_temp, l_cond, l_line, strip }; for (int i = 0; i < 5; i++) enter_up(a[i], i + 2); anim(side, a_tx, 40, 0, 460, 160, NULL); anim(side, a_opa, 0, 255, 320, 160, NULL); }
    plat_scene_run(true);
    if (!beat_t) beat_t = lv_timer_create(beat, 10, NULL);
}
const page_t PG_WEATHER = { .title = "Weather", .build = b_weather, .closed = left, .full = true };

/* ================================================================= places */
#define PW 684
static lv_obj_t *field, *res; static wx_place_t *fnd; static int nf; static uint32_t f_rev; static bool asked;
static void res_gone(lv_event_t *e) { if (res == lv_event_get_target_obj(e)) res = NULL; }
static void add(lv_event_t *e) { int i = (intptr_t)lv_event_get_user_data(e); if (fnd && i < nf) plat_wx_add(&fnd[i]); sel = demo = -1; asked = false; page_back(); }
static void select_(lv_event_t *e) { plat_wx_select((intptr_t)lv_event_get_user_data(e)); sel = demo = -1; page_back(); }
static void later(void *u) { (void)u; if (page_top(&PG_PLACES)) page_rebuild(); }
static void del(lv_event_t *e) { plat_wx_remove((intptr_t)lv_event_get_user_data(e)); lv_async_call(later, NULL); }
static void try_(lv_event_t *e) { demo = (intptr_t)lv_event_get_user_data(e); sel = -1; page_back(); }
static void unit(lv_event_t *e) { cfg.wx_f = (intptr_t)lv_event_get_user_data(e); plat_cfg_save(); lv_async_call(later, NULL); }
static lv_obj_t *group(lv_obj_t *b) { lv_obj_t *g = box(b, 0, 0, PW, LV_SIZE_CONTENT); bg(g, T.row, 18); lv_obj_set_flex_flow(g, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_ver(g, 6, 0); return g; }
static void head(lv_obj_t *b, const char *s) { lv_obj_t *h = txt(b, s, fnt(F_CAP, true), T.text2); lv_obj_set_width(h, PW - 20); lv_obj_set_style_pad_top(h, 12, 0); }
static lv_obj_t *place(lv_obj_t *g, const char *ic, uint32_t c, const char *a, const char *s, lv_event_cb_t cb, int i)
{
    lv_obj_t *r = box(g, 0, 0, PW, 64); lv_obj_set_style_bg_color(r, COL(T.row_press), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(r, 255, LV_STATE_PRESSED); lv_obj_set_style_radius(r, 14, 0);
    lv_obj_t *l = txt(r, ic, &ic24, c); lv_obj_align(l, LV_ALIGN_LEFT_MID, 22, 0);
    l = txt(r, a, fnt(F_BODY, true), T.text); lv_obj_set_pos(l, 64, 9); lv_obj_set_width(l, 520); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(fnt(F_BODY, true)));
    l = txt(r, s, fnt(0, false), T.text2); lv_obj_set_pos(l, 64, 12 + lv_font_get_line_height(fnt(F_BODY, true))); lv_obj_set_width(l, 520); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(fnt(0, false)));
    tap(r, cb, (void *)(intptr_t)i);
    return r;
}
static void results(void)
{
    if (!res) return;
    lv_obj_clean(res);
    lv_obj_set_flag(res, LV_OBJ_FLAG_HIDDEN, !asked);
    if (!asked) return;
    if (nf > 0) { for (int i = 0; i < nf; i++) enter_up(place(res, IC_PLUS, T.accent, fnd[i].name, fnd[i].region, add, i), i); return; }
    lv_obj_t *l = txt(res, nf == -1 ? "Searching" : nf == -2 ? "Couldn't search. Check the Wi-Fi connection." : "No place with that name. Check the spelling.", fnt(F_BODY, false), T.text2); lv_obj_set_style_pad_all(l, 16, 0);
}
static void go(lv_event_t *e)
{
    (void)e; const char *s = lv_textarea_get_text(field); while (*s == ' ') s++;
    if (strlen(s) < 2) { toast(IC_INFO, T.accent, "Type at least two letters"); return; }
    asked = true; nf = -1; plat_wx_search(s); kbd_close(); results();
}
static void edit(lv_event_t *e) { (void)e; kbd_open(field, "Search", go); }
static void p_tick(void) { uint32_t r; if (!asked || !fnd) return; int n = plat_wx_found(NULL, &r); if (r == f_rev) return; n = plat_wx_found(fnd, &r); f_rev = r; nf = n; results(); }
static void b_places(lv_obj_t *b)
{
    if (!fnd) fnd = lv_calloc(8, sizeof *fnd);
    field = kbd_field(b, "Search for a city", false, 40); lv_obj_set_width(field, PW); lv_obj_add_event_cb(field, edit, LV_EVENT_CLICKED, NULL);
    res = group(b); lv_obj_add_event_cb(res, res_gone, LV_EVENT_DELETE, NULL); results();
    static wx_places_t P; plat_wx_places(&P);
    head(b, "Your places"); lv_obj_t *g = group(b);
    for (int i = 0; i < P.n; i++) {
        lv_obj_t *r = place(g, i == P.sel ? IC_CHECK_CIRCLE : IC_MAP_PIN, i == P.sel ? T.accent : T.text2, P.p[i].name, P.p[i].region, select_, i);
        if (P.n > 1) { lv_obj_t *d = box(r, 0, 0, 60, 60); lv_obj_align(d, LV_ALIGN_RIGHT_MID, -4, 0); lv_obj_set_style_opa(d, 120, LV_STATE_PRESSED); lv_obj_t *l = txt(d, IC_TRASH, &ic24, T.text2); lv_obj_center(l); tap(d, del, (void *)(intptr_t)i); }
    }
    head(b, "Preview a scene"); g = box(b, 0, 0, PW, LV_SIZE_CONTENT); lv_obj_set_flex_flow(g, LV_FLEX_FLOW_ROW_WRAP); lv_obj_set_style_pad_gap(g, 10, 0);
    for (int i = 0; i < ND; i++) pill(g, DEMO[i].name, false, try_, (void *)(intptr_t)i);
    head(b, "Units"); g = box(b, 0, 0, PW, 52); lv_obj_set_flex_flow(g, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(g, 10, 0);
    pill(g, "\xC2\xB0""C, km/h", !cfg.wx_f, unit, (void *)0); pill(g, "\xC2\xB0""F, mph", cfg.wx_f, unit, (void *)1);
    lv_obj_t *l = txt(b, "Weather data by Open-Meteo.com (CC BY 4.0). Icons: Meteocons by Bas Milius.", fnt(0, false), T.text2); lv_obj_set_width(l, PW - 20); lv_obj_set_style_pad_top(l, 14, 0);
}
static void p_left(void) { asked = false; }
const page_t PG_PLACES = { .title = "Places", .build = b_places, .tick = p_tick, .closed = p_left };
