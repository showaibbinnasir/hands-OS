#include "ui.h"
#include "../games.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

theme_t T;
cfg_t cfg = { .ver = 2, .brightness = 80, .mode = MODE_NIGHT, .text_size = 1, .contrast = 1, .h24 = 1, .timeout = 0, .wifi_on = 1, .bt_on = 1, .volume = 60, .repeat = 1 };
lv_obj_t *g_home, *g_pages, *g_over;

/* ------------------------------------------------------------------ fonts */
#define EACH(X) X(15) X(17) X(20) X(22) X(25) X(28) X(33) X(40) X(48) X(60)
#define D(n) LV_FONT_DECLARE(fr_##n) LV_FONT_DECLARE(fs_##n)
EACH(D)
LV_FONT_DECLARE(icon_18) LV_FONT_DECLARE(icon_24) LV_FONT_DECLARE(icon_32) LV_FONT_DECLARE(icon_56)
static lv_font_t reg[10], semi_[10];
lv_font_t ic18, ic24, ic32, ic56;
static void fonts_init(void)
{
    int i = 0;
#define L(n) reg[i] = fr_##n; semi_[i] = fs_##n; i++;
    EACH(L)
    ic18 = icon_18; ic24 = icon_24; ic32 = icon_32; ic56 = icon_56;
    for (i = 0; i < 10; i++) {
        const lv_font_t *fb = i < 2 ? &ic18 : i < 6 ? &ic24 : &ic32;
        reg[i].fallback = fb; semi_[i].fallback = fb;
    }
}
const lv_font_t *fnt(int step, bool semi)
{
    int i = step + cfg.text_size - 1;
    if (step >= F_BIG) i = step + (cfg.text_size > 1) - (cfg.text_size == 0);
    i = LV_CLAMP(0, i, 9);
    return (semi || cfg.bold) ? &semi_[i] : &reg[i];
}

/* ------------------------------------------------------------------ theme */
static const uint32_t ACC[6][2] = { {0x1D6BF3, 0x4C93FF}, {0x7A4DF0, 0xA585FF}, {0xD93A7C, 0xFF6BA6}, {0xD4570A, 0xFF9447}, {0x0B8A5F, 0x35D39A}, {0x0A7F9C, 0x37C6E6} };
static bool is_night(void)
{
    if (cfg.mode != MODE_AUTO) return cfg.mode == MODE_NIGHT;
    struct tm t;
    return !plat_time(&t) || t.tm_hour < 7 || t.tm_hour >= 19;
}
void theme_compute(void)
{
    T.night = is_night();
    if (T.night) {
        T = (theme_t){ .bg = 0x0B0E17, .row = 0x181C29, .row_press = 0x242B3E, .line = 0x252C3D, .text = 0xF2F5FB, .text2 = 0x9AA5BC,
            .on_accent = 0xFFFFFF, .danger = 0xFF6B6B, .ok = 0x3DDC97, .panel = 0x121725, .key = 0x2A3246, .key2 = 0x1C2233, .key_press = 0x4A5672,
            .field = 0x0B0E17, .card = 0x10162A, .night = true };
        if (cfg.contrast == 0) { T.text = 0xD5DBE7; T.text2 = 0x7F8AA2; }
        if (cfg.contrast == 2) { T.text = 0xFFFFFF; T.text2 = 0xD3DBEA; T.bg = 0x000000; T.panel = 0x0A0D15; T.line = 0x55617A; T.field = 0x000000; }
    } else {
        T = (theme_t){ .bg = 0xEDF0F6, .row = 0xFFFFFF, .row_press = 0xE0E6F0, .line = 0xE1E6EE, .text = 0x131A28, .text2 = 0x5C677D,
            .on_accent = 0xFFFFFF, .danger = 0xC92A3B, .ok = 0x0E8A5B, .panel = 0xF8F9FC, .key = 0xFFFFFF, .key2 = 0xBFC7D5, .key_press = 0xA9B4C8,
            .field = 0xEDF0F6, .card = 0xFFFFFF, .night = false };
        if (cfg.contrast == 0) { T.text = 0x38425A; T.text2 = 0x76819A; }
        if (cfg.contrast == 2) { T.text = 0x000000; T.text2 = 0x2B3446; T.line = 0x8A94A8; }
    }
    T.accent = ACC[cfg.accent % 6][T.night];
    if (T.night) T.on_accent = 0x07101F;
}

/* --------------------------------------------------------------- building */
lv_obj_t *box(lv_obj_t *p, int x, int y, int w, int h)
{
    lv_obj_t *o = lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}
lv_obj_t *txt(lv_obj_t *p, const char *s, const lv_font_t *f, uint32_t c)
{
    lv_obj_t *l = lv_label_create(p);
    lv_label_set_text(l, s);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, COL(c), 0);
    return l;
}
void bg(lv_obj_t *o, uint32_t c, int radius)
{
    lv_obj_set_style_bg_color(o, COL(c), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
}
void tap(lv_obj_t *o, lv_event_cb_t cb, void *u)
{
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(o, cb, LV_EVENT_CLICKED, u);
}
lv_obj_t *pill(lv_obj_t *p, const char *label, bool primary, lv_event_cb_t cb, void *u)
{
    lv_obj_t *b = box(p, 0, 0, LV_SIZE_CONTENT, 50);
    lv_obj_set_style_min_width(b, 120, 0);
    lv_obj_set_style_pad_hor(b, 28, 0);
    bg(b, primary ? T.accent : T.row_press, 25);
    lv_obj_set_style_bg_color(b, lv_color_mix(primary ? lv_color_white() : COL(T.text), COL(primary ? T.accent : T.row_press), 40), LV_STATE_PRESSED);
    lv_obj_set_style_opa(b, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_t *l = txt(b, label, fnt(F_BODY, true), primary ? T.on_accent : T.text);
    lv_obj_center(l);
    tap(b, cb, u);
    return b;
}
const char *wifi_icon(int r) { return r > -60 ? IC_WIFI_HIGH : r > -74 ? IC_WIFI_MEDIUM : IC_WIFI_LOW; }

/* -------------------------------------------------------------- animation */
int32_t ease(const lv_anim_t *a)      // fast start, long soft landing
{
    float t = a->duration ? (float)a->act_time / a->duration : 1.f;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    float u = 1.f - t; u *= u; u *= u;
    return a->start_value + (int32_t)lroundf((a->end_value - a->start_value) * (1.f - u));
}
void anim(void *var, anim_cb f, int from, int to, int ms, int delay, lv_anim_completed_cb_t done)
{
    lv_anim_t a;
    lv_anim_init(&a);
    if (cfg.reduce_motion) { ms = LV_MIN(ms, 60); delay = LV_MIN(delay, 60); }
    lv_anim_set_var(&a, var);
    lv_anim_set_exec_cb(&a, f);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_duration(&a, ms);
    lv_anim_set_delay(&a, delay);
    lv_anim_set_early_apply(&a, true);
    lv_anim_set_path_cb(&a, ease);
    if (done) lv_anim_set_completed_cb(&a, done);
    lv_anim_start(&a);
}
void a_x(void *o, int32_t v) { lv_obj_set_x(o, v); }
void a_y(void *o, int32_t v) { lv_obj_set_y(o, v); }
void a_opa(void *o, int32_t v) { lv_obj_set_style_opa(o, v, 0); }
void a_ty(void *o, int32_t v) { lv_obj_set_style_translate_y(o, v, 0); }
void a_tx(void *o, int32_t v) { lv_obj_set_style_translate_x(o, v, 0); }
void enter_up(lv_obj_t *o, int i)
{
    if (cfg.reduce_motion) return;
    anim(o, a_ty, 26, 0, 420, i * 45, NULL);
    anim(o, a_opa, 0, 255, 300, i * 45, NULL);
}

/* ------------------------------------------------------------------ toast */
static lv_obj_t *s_toast;
static void toast_gone(lv_anim_t *a) { if (s_toast == a->var) s_toast = NULL; lv_obj_delete(a->var); }
static void toast_hide(lv_timer_t *t)
{
    lv_obj_t *o = lv_timer_get_user_data(t);
    if (o == s_toast) { lv_anim_delete(o, a_y); anim(o, a_y, lv_obj_get_y(o), -70, 260, 0, toast_gone); }
}
void toast(const char *icon, uint32_t color, const char *msg)
{
    if (s_toast) { lv_anim_delete(s_toast, NULL); lv_obj_delete(s_toast); }
    lv_obj_t *o = s_toast = box(lv_layer_sys(), 0, -70, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    bg(o, T.night ? 0x28314A : 0xFFFFFF, 27);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_border_color(o, COL(T.line), 0);
    lv_obj_set_style_pad_hor(o, 22, 0); lv_obj_set_style_pad_ver(o, 13, 0); lv_obj_set_style_pad_column(o, 12, 0);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_align(o, LV_ALIGN_TOP_MID);
    txt(o, icon, &ic24, color);
    lv_obj_t *l = txt(o, msg, fnt(F_BODY, false), T.text);
    lv_obj_set_style_max_width(l, 560, 0);
    anim(o, a_y, -70, 46, 420, 0, NULL);
    lv_timer_t *t = lv_timer_create(toast_hide, 3200, o);
    lv_timer_set_repeat_count(t, 1);
}

/* ----------------------------------------------------------------- dialog */
typedef struct { dlg_cb cb; void *u; lv_obj_t *root; } dlg_t;
static int dlg_n;
bool dialog_any(void) { return dlg_n > 0; }
static void dlg_free(lv_event_t *e) { dlg_n--; free(lv_event_get_user_data(e)); }
static void dlg_end(dlg_t *d, bool ok) { dlg_cb cb = d->cb; void *u = d->u; lv_obj_delete(d->root); if (cb) cb(ok, u); }
static void dlg_ok(lv_event_t *e) { dlg_end(lv_event_get_user_data(e), true); }
static void dlg_no(lv_event_t *e) { dlg_end(lv_event_get_user_data(e), false); }
lv_obj_t *dialog(const char *icon, uint32_t color, const char *title, const char *msg, const char *ok, const char *cancel, dlg_cb cb, void *u)
{
    dlg_t *d = malloc(sizeof *d);
    dlg_n++;
    lv_obj_t *s = box(lv_layer_top(), 0, 0, SW, SH);
    *d = (dlg_t){ cb, u, s };
    lv_obj_add_flag(s, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s, 150, 0);
    lv_obj_add_event_cb(s, dlg_free, LV_EVENT_DELETE, d);
    lv_obj_t *c = box(s, 0, 0, 460, LV_SIZE_CONTENT);
    lv_obj_center(c);
    bg(c, T.night ? 0x1B2133 : 0xFFFFFF, 26);
    lv_obj_set_style_pad_all(c, 26, 0); lv_obj_set_style_pad_row(c, 10, 0);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    txt(c, icon, &ic32, color);
    lv_obj_t *l = txt(c, title, fnt(F_TITLE, true), T.text);
    lv_obj_set_width(l, 408); lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    l = txt(c, msg, fnt(F_BODY, false), T.text2);
    lv_obj_set_width(l, 408); lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t *r = box(c, 0, 0, 408, 62);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(r, 14, 0);
    if (cancel) { lv_obj_t *b = pill(r, cancel, false, dlg_no, d); lv_obj_set_flex_grow(b, 1); }
    lv_obj_t *b = pill(r, ok, true, dlg_ok, d); lv_obj_set_flex_grow(b, 1);
    anim(s, a_opa, 0, 255, 180, 0, NULL);
    anim(c, a_ty, 34, 0, 360, 0, NULL);
    return s;
}

/* -------------------------------------------------------- sleep and events */
static lv_obj_t *s_sleep;
static void wake(lv_event_t *e) { (void)e; lv_obj_delete_async(s_sleep); s_sleep = NULL; plat_brightness(cfg.brightness); }
bool ui_asleep(void) { return s_sleep != NULL; }
void ui_wake(void) { if (s_sleep) wake(NULL); }
static void tidy(void *u) { (void)u; plat_tidy(); }
static void tick(lv_timer_t *t)
{
    (void)t;
    static int n;
    plat_ev_t e;
    while (plat_poll(&e)) sheets_event(&e);
    if (!page_any()) home_tick();
    home_tidy();
    { static uint32_t left; static bool was; bool in = page_any(); if (was && !in) left = lv_tick_get() | 1; was = in; if (in) left = 0; if (left && lv_tick_elaps(left) > 700) { left = 0; plat_work(tidy, NULL); } }     // an app was closed: it gives its memory back
    files_tick();
    agents_tick();
    store_ui_tick();
    share_tick();
    pages_tick();
    panel_tick();
    if (!s_sleep) upd_tick();
    if (++n % 16 == 0) {
        static const uint16_t mins[] = { 0, 1, 5, 15, 30 };
        uint32_t lim = mins[cfg.timeout % 5] * 60000u;
        if (lim && !s_sleep && lv_display_get_inactive_time(NULL) > lim) {
            s_sleep = box(lv_layer_sys(), 0, 0, SW, SH);
            lv_obj_add_flag(s_sleep, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(s_sleep, wake, LV_EVENT_CLICKED, NULL);
            plat_brightness(0);
        }
        if (cfg.mode == MODE_AUTO && T.night != is_night()) ui_refresh_all();
    }
}
void ui_refresh_all(void)
{
    bool was = T.night;
    theme_compute();
    lv_obj_set_style_bg_color(lv_screen_active(), COL(T.bg), 0);
    if (was != T.night) home_art_theme();
    home_restyle();
    panel_restyle();
    pages_restyle();
}
void ui_init(void)
{
    fonts_init();
    theme_compute();
    lv_obj_t *s = lv_screen_active();
    lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    g_home = box(s, 0, 0, SW, SH);
    g_pages = box(s, 0, 0, SW, SH);
    g_over = box(s, 0, 0, SW, SH);
    home_create();
    panel_create();
    mus_init();
    bar_show(false);
    lv_obj_add_flag(g_home, LV_OBJ_FLAG_HIDDEN);
    boot_start();
    lv_timer_create(tick, 125, NULL);
}
