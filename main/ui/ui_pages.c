// Page stack, settings pages and the sheets for joining networks and pairing devices.
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define CW 660

/* ============================================================= page stack */
typedef struct { const page_t *pg; lv_obj_t *root, *body; bool stale; } ent_t;
static ent_t st[6];
static int top;
static bool busy;
bool page_entering;
static lv_obj_t *veil;
static struct { lv_area_t r; uint32_t c, to; } from;

bool page_any(void) { return top > 0; }
bool page_top(const page_t *pg) { return top > 0 && !busy && st[top - 1].pg == pg; }
bool page_dark(void) { return top > 0 && st[top - 1].pg->full; }
#define FULL_BG 0x07090F
static const char *title_of(const page_t *p) { return p->name ? p->name() : p->title; }
static void back_cb(lv_event_t *e) { (void)e; if (!busy && top && st[top - 1].pg->up && st[top - 1].pg->up()) return; page_back(); }
static int swap_y = -1;
static void fill(ent_t *p, bool animate)
{
    const char *prev = p > st ? title_of(p[-1].pg) : "Home";
    int y = p->body ? lv_obj_get_scroll_y(p->body) : 0;
    if (p->pg->up_name && p->pg->up_name()) prev = p->pg->up_name();
    if (swap_y >= 0) { y = swap_y; swap_y = -1; }
    lv_obj_clean(p->root);
    bool full = p->pg->full;
    lv_obj_set_style_bg_color(p->root, COL(full ? FULL_BG : T.bg), 0);
    if (full) { page_entering = animate; p->pg->build(box(p->root, 0, 0, SW, SH)); page_entering = false; p->body = NULL; }
    else {
    lv_obj_t *b = p->body = box(p->root, 0, 94, SW, SH - 94);
    lv_obj_add_flag(b, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(b, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(b, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_set_style_width(b, 4, LV_PART_SCROLLBAR); lv_obj_set_style_radius(b, 2, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(b, COL(T.text2), LV_PART_SCROLLBAR); lv_obj_set_style_bg_opa(b, 140, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_right(b, 6, LV_PART_SCROLLBAR);
    lv_obj_set_flex_flow(b, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(b, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_top(b, 4, 0); lv_obj_set_style_pad_bottom(b, 28, 0); lv_obj_set_style_pad_row(b, 8, 0);
    }
    lv_obj_t *h = box(p->root, 0, BAR_H, full ? 300 : SW, 56), *b = p->body;
    if (!full) { bg(h, T.bg, 0); lv_obj_t *t = txt(h, title_of(p->pg), fnt(F_SUB, true), T.text); lv_obj_set_style_max_width(t, 400, 0); lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_style_max_height(t, lv_font_get_line_height(fnt(F_SUB, true)), 0); lv_obj_center(t); }
    uint32_t fg = full ? 0xFFFFFF : T.accent;
    lv_obj_t *k = box(h, 8, 3, LV_SIZE_CONTENT, 50);
    lv_obj_set_style_pad_hor(k, 10, 0); lv_obj_set_style_radius(k, 14, 0);
    lv_obj_set_style_bg_color(k, COL(full ? 0xFFFFFF : T.row_press), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(k, full ? 50 : 255, LV_STATE_PRESSED);
    lv_obj_set_flex_flow(k, LV_FLEX_FLOW_ROW); lv_obj_set_flex_align(k, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(k, 4, 0);
    txt(k, IC_CARET_LEFT, &ic24, fg); lv_obj_t *pl = txt(k, prev, fnt(F_BODY, false), fg);
    lv_obj_set_style_max_width(pl, full ? 200 : 150, 0); lv_label_set_long_mode(pl, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_style_max_height(pl, lv_font_get_line_height(fnt(F_BODY, false)), 0);
    tap(k, back_cb, NULL);
    lv_obj_set_ext_click_area(k, 8);
    p->stale = false;
    bar_style();
    if (full) return;
    p->pg->build(b);
    if (y) { lv_obj_update_layout(b); lv_obj_scroll_to_y(b, y, LV_ANIM_OFF); }
    if (animate) for (uint32_t i = 0; i < lv_obj_get_child_count(b) && i < 9; i++) enter_up(lv_obj_get_child(b, i), i);
}
static ent_t *push(const page_t *pg, bool animate)
{
    ent_t *p = &st[top++];
    *p = (ent_t){ .pg = pg };
    p->root = box(g_pages, 0, 0, SW, SH);
    lv_obj_add_flag(p->root, LV_OBJ_FLAG_CLICKABLE);
    bg(p->root, T.bg, 0);
    fill(p, animate);
    return p;
}
static void a_grow(void *o, int32_t v)       // 0 = tile, 1000 = full screen
{
    lv_area_t *r = &from.r;
    int w = lv_area_get_width(r), h = lv_area_get_height(r);
    lv_obj_set_pos(o, r->x1 - r->x1 * v / 1000, r->y1 - r->y1 * v / 1000);
    lv_obj_set_size(o, w + (SW - w) * v / 1000, h + (SH - h) * v / 1000);
    lv_obj_set_style_radius(o, 24 - 24 * v / 1000, 0);
    lv_obj_set_style_bg_color(o, lv_color_mix(COL(from.to), COL(from.c), LV_MIN(255, v * 255 / 800)), 0);
}
static const page_t *const *want; static int nwant;
static const page_t *one[1];
static void grown(lv_anim_t *a)
{
    (void)a;
    for (int i = 0; i < nwant; i++) { ent_t *p = push(want[i], i == nwant - 1); if (i < nwant - 1) lv_obj_add_flag(p->root, LV_OBJ_FLAG_HIDDEN); }
    lv_obj_add_flag(g_home, LV_OBJ_FLAG_HIDDEN);
    lv_obj_delete(veil); veil = NULL; busy = false;
}
static void from_home(void)
{
    busy = true;
    from.to = want[nwant - 1]->full ? FULL_BG : T.bg;
    home_tile_rect(&from.r, &from.c);
    veil = box(g_over, 0, 0, 10, 10);
    lv_obj_add_flag(veil, LV_OBJ_FLAG_CLICKABLE);
    bg(veil, from.c, 24);
    anim(veil, a_grow, 0, 1000, 400, 0, grown);
}
static void pushed(lv_anim_t *a) { (void)a; lv_obj_add_flag(st[top - 2].root, LV_OBJ_FLAG_HIDDEN); busy = false; }
void page_open(const page_t *pg)
{
    if (busy || top >= 6) return;
    kbd_close();
    if (!top) { one[0] = pg; want = one; nwant = 1; from_home(); return; }
    busy = true;
    ent_t *p = push(pg, false);
    anim(st[top - 2].root, a_x, 0, -220, 400, 0, NULL);
    anim(p->root, a_x, SW, 0, 400, 0, pushed);
}
static bool upd_ready(void) { upd_info_t u; plat_upd_get(&u); return u.state == UPD_AVAILABLE; }
void page_deep(const page_t *const *chain, int n) { if (busy || top) return; want = chain; nwant = n; from_home(); }
static void popped(lv_anim_t *a) { (void)a; ent_t *p = &st[top]; lv_obj_delete(p->root); *p = (ent_t){0}; busy = false; }
static void shrunk(lv_anim_t *a) { (void)a; lv_obj_delete(veil); veil = NULL; busy = false; }
void page_back(void)
{
    if (busy || !top) return;
    kbd_close(); sheet_close();
    busy = true;
    ent_t *p = &st[--top];
    if (p->pg->closed) p->pg->closed();
    bool was_full = p->pg->full;
    if (top) {
        ent_t *q = &st[top - 1];
        lv_obj_remove_flag(q->root, LV_OBJ_FLAG_HIDDEN);
        fill(q, false);                      // values may have changed while it was covered
        anim(q->root, a_x, -220, 0, 380, 0, NULL);
        anim(p->root, a_x, 0, SW, 380, 0, popped);
        return;
    }
    lv_obj_delete(p->root); *p = (ent_t){0};
    lv_obj_remove_flag(g_home, LV_OBJ_FLAG_HIDDEN);
    home_restyle();
    home_tile_rect(&from.r, &from.c);
    veil = box(g_over, 0, 0, SW, SH);
    lv_obj_add_flag(veil, LV_OBJ_FLAG_CLICKABLE);
    from.to = was_full ? FULL_BG : T.bg;
    bar_style();
    bg(veil, from.to, 0);
    anim(veil, a_grow, 1000, 0, 380, 0, shrunk);
}
void page_rebuild(void) { if (top) fill(&st[top - 1], false); }
void page_swap(int y, bool animate) { if (top) { swap_y = y; fill(&st[top - 1], animate); swap_y = -1; } }
static void rebuild_async(void *u) { (void)u; ui_refresh_all(); }
static void refresh_later(void) { plat_cfg_save(); lv_async_call(rebuild_async, NULL); }   // never rebuild from inside a control's own event
void pages_restyle(void) { page_rebuild(); }
void pages_tick(void) { if (top && !busy && st[top - 1].pg->tick) st[top - 1].pg->tick(); }

/* ========================================================= building blocks */
static lv_obj_t *group(lv_obj_t *p)
{
    lv_obj_t *g = box(p, 0, 0, CW, LV_SIZE_CONTENT);
    bg(g, T.row, 18);
    lv_obj_set_flex_flow(g, LV_FLEX_FLOW_COLUMN);
    return g;
}
static lv_obj_t *caption(lv_obj_t *p, const char *s)
{
    lv_obj_t *l = txt(p, s, fnt(F_CAP, false), T.text2);
    lv_obj_set_width(l, CW - 36);
    return l;
}
static lv_obj_t *heading(lv_obj_t *p, const char *s)
{
    lv_obj_t *l = txt(p, s, fnt(F_CAP, true), T.text2);
    lv_obj_set_width(l, CW - 36);
    lv_obj_set_style_pad_top(l, 12, 0);
    return l;
}
// one line in a group; the right side is laid out from the edge inwards
static lv_obj_t *row(lv_obj_t *g, const char *icon, uint32_t tint, const char *title, const char *sub, lv_event_cb_t cb, void *u)
{
    int first = lv_obj_get_child_count(g) == 0, h = lv_font_get_line_height(fnt(F_BODY, false)) + (sub ? lv_font_get_line_height(fnt(F_CAP, false)) + 24 : 36);
    lv_obj_t *r = box(g, 0, 0, CW, LV_MAX(h, 62));
    lv_obj_set_style_radius(r, 18, 0);
    if (!first) { lv_obj_t *ln = box(r, icon ? 66 : 20, 0, CW - (icon ? 86 : 40), 1); bg(ln, T.line, 0); }
    if (icon) {
        lv_obj_t *b = box(r, 16, 0, 38, 38);
        bg(b, tint, 11); lv_obj_align(b, LV_ALIGN_LEFT_MID, 16, 0);
        lv_obj_t *i = txt(b, icon, &ic24, 0xFFFFFF); lv_obj_center(i);
    }
    int x = icon ? 68 : 20;
    lv_obj_t *t = txt(r, title, fnt(F_BODY, false), T.text);
    lv_obj_set_width(t, CW - x - 190); lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(t, lv_font_get_line_height(fnt(F_BODY, false)));
    lv_obj_align(t, LV_ALIGN_LEFT_MID, x, sub ? -lv_font_get_line_height(fnt(F_CAP, false)) / 2 : 0);
    if (sub) { lv_obj_t *s = txt(r, sub, fnt(F_CAP, false), T.text2); lv_obj_align(s, LV_ALIGN_LEFT_MID, x, lv_font_get_line_height(fnt(F_BODY, false)) / 2); }
    if (cb) {
        lv_obj_set_style_bg_color(r, COL(T.row_press), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(r, 255, LV_STATE_PRESSED);
        tap(r, cb, u);
    }
    return r;
}
static lv_obj_t *value(lv_obj_t *r, const char *s, bool chevron)
{
    int x = -18;
    if (chevron) { lv_obj_t *c = txt(r, IC_CARET_RIGHT, &ic18, T.text2); lv_obj_align(c, LV_ALIGN_RIGHT_MID, x, 0); x -= 28; }
    lv_obj_t *v = txt(r, s, fnt(F_BODY, false), T.text2);
    lv_obj_set_style_max_width(v, 230, 0); lv_label_set_long_mode(v, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_style_max_height(v, lv_font_get_line_height(fnt(F_BODY, false)), 0);
    lv_obj_align(v, LV_ALIGN_RIGHT_MID, x, 0);
    return v;
}
static lv_obj_t *toggle(lv_obj_t *r, bool on, lv_event_cb_t cb, void *u)
{
    lv_obj_t *s = lv_switch_create(r);
    lv_obj_remove_style_all(s);
    lv_obj_set_size(s, 62, 36);
    lv_obj_align(s, LV_ALIGN_RIGHT_MID, -18, 0);
    lv_obj_set_ext_click_area(s, 14);
    lv_obj_set_style_radius(s, 18, 0); lv_obj_set_style_radius(s, 18, LV_PART_INDICATOR); lv_obj_set_style_radius(s, 18, LV_PART_KNOB);
    lv_obj_set_style_bg_color(s, COL(T.night ? 0x3A435A : 0xC6CEDB), 0); lv_obj_set_style_bg_opa(s, 255, 0);
    lv_obj_set_style_bg_color(s, COL(T.accent), LV_PART_INDICATOR | LV_STATE_CHECKED); lv_obj_set_style_bg_opa(s, 255, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(s, lv_color_white(), LV_PART_KNOB); lv_obj_set_style_bg_opa(s, 255, LV_PART_KNOB); lv_obj_set_style_pad_all(s, -4, LV_PART_KNOB);
    lv_obj_set_style_anim_duration(s, cfg.reduce_motion ? 0 : 200, 0);
    lv_obj_set_state(s, LV_STATE_CHECKED, on);
    lv_obj_add_event_cb(s, cb, LV_EVENT_VALUE_CHANGED, u);
    return s;
}
static bool sw_on(lv_event_t *e) { return lv_obj_has_state(lv_event_get_target_obj(e), LV_STATE_CHECKED); }

/* segmented choice with a sliding highlight */
typedef struct { uint8_t *v; void (*changed)(void); int n, w; lv_obj_t *pill, *lab[5]; } seg_t;
static void seg_free(lv_event_t *e) { free(lv_event_get_user_data(e)); }
static void seg_tap(lv_event_t *e)
{
    seg_t *s = lv_event_get_user_data(e);
    lv_point_t p; lv_indev_get_point(lv_indev_active(), &p);
    lv_area_t a; lv_obj_get_coords(lv_event_get_target_obj(e), &a);
    int i = LV_CLAMP(0, (p.x - a.x1 - 4) / s->w, s->n - 1);
    if (i == *s->v) return;
    anim(s->pill, a_x, 4 + *s->v * s->w, 4 + i * s->w, 280, 0, NULL);
    lv_obj_set_style_text_color(s->lab[*s->v], COL(T.text2), 0); lv_obj_set_style_text_color(s->lab[i], COL(T.on_accent), 0);
    *s->v = i;
    if (s->changed) s->changed();
}
static void segment(lv_obj_t *g, const char *title, const char *const *names, int n, uint8_t *v, void (*changed)(void))
{
    int first = lv_obj_get_child_count(g) == 0, lh = lv_font_get_line_height(fnt(F_BODY, false));
    lv_obj_t *r = box(g, 0, 0, CW, lh + 84);
    if (!first) { lv_obj_t *ln = box(r, 20, 0, CW - 40, 1); bg(ln, T.line, 0); }
    lv_obj_t *t = txt(r, title, fnt(F_BODY, false), T.text); lv_obj_set_pos(t, 20, 12);
    lv_obj_t *c = box(r, 16, lh + 22, CW - 32, 48);
    bg(c, T.night ? 0x0B0E17 : 0xE7ECF4, 15);
    seg_t *s = calloc(1, sizeof *s);
    s->v = v; s->changed = changed; s->n = n; s->w = (CW - 40) / n;
    s->pill = box(c, 4 + *v * s->w, 4, s->w, 40); bg(s->pill, T.accent, 12);
    for (int i = 0; i < n; i++) {
        lv_obj_t *l = s->lab[i] = txt(c, names[i], fnt(LV_MIN(F_BODY, F_BODY + 2 - cfg.text_size), i == *v), i == *v ? T.on_accent : T.text2);
        lv_obj_set_width(l, s->w); lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(l, LV_ALIGN_LEFT_MID, 4 + i * s->w, 0);
    }
    tap(c, seg_tap, s);
    lv_obj_add_event_cb(c, seg_free, LV_EVENT_DELETE, s);
}

/* =============================================================== Settings */
static void go_cb(lv_event_t *e) { page_open(lv_event_get_user_data(e)); }
static const char *net_word(const wifi_info_t *w)
{
    return w->state == NET_CONNECTED ? w->ssid : w->state == NET_CONNECTING ? "Connecting" : w->state == NET_OFF ? "Off" : w->state == NET_STARTING ? "Starting" : w->state == NET_UNAVAILABLE ? "Unavailable" : "Not connected";
}
static void b_settings(lv_obj_t *b)
{
    static wifi_info_t w; plat_wifi_get(&w);
    lv_obj_t *g = group(b);
    value(row(g, IC_BROADCAST, 0x2F7BF6, "Network", "Wi-Fi and Bluetooth", go_cb, (void *)&PG_NETWORK), w.state == NET_CONNECTED ? w.ssid : "", true);
    char s[16]; snprintf(s, sizeof s, "%d%%", cfg.brightness);
    value(row(g, IC_MONITOR, 0x7A5AF5, "Display", "Brightness, night mode, text", go_cb, (void *)&PG_DISPLAY), s, true);
    value(row(g, IC_SHIELD_CHECK, 0x12A37A, "Version", "About and updates", go_cb, (void *)&PG_VERSION), upd_ready() ? "Update available" : OS_VERSION, true);
}
static void b_network(lv_obj_t *b)
{
    static wifi_info_t w; static bt_info_t t;
    plat_wifi_get(&w); plat_bt_get(&t);
    lv_obj_t *g = group(b);
    value(row(g, IC_WIFI_HIGH, 0x2F7BF6, "Wi-Fi", NULL, go_cb, (void *)&PG_WIFI), net_word(&w), true);
    value(row(g, IC_BLUETOOTH, 0x3558E8, "Bluetooth", NULL, go_cb, (void *)&PG_BT), t.state == NET_ON ? "On" : t.state == NET_STARTING ? "Starting" : t.state == NET_UNAVAILABLE ? "Unavailable" : "Off", true);
    caption(b, "This device uses 2.4 GHz Wi-Fi and Bluetooth Low Energy.");
}

/* ================================================================== Wi-Fi */
static wifi_info_t W;
static lv_obj_t *w_list;
static uint32_t w_rev;
static void w_sw(lv_event_t *e) { plat_wifi_enable(sw_on(e)); w_rev = 0; }
static void do_forget(bool ok, void *u) { if (ok) plat_wifi_forget(u); free(u); }
static void do_leave(bool ok, void *u) { (void)u; if (ok) plat_wifi_disconnect(); }
static void w_current(lv_event_t *e)
{
    (void)e; char m[120];
    snprintf(m, sizeof m, "Address %s\nSignal %d dBm", W.ip, W.rssi);
    dialog(wifi_icon(W.rssi), T.accent, W.ssid, m, "Disconnect", "Close", do_leave, NULL);
}
static void w_forget(lv_event_t *e)
{
    int i = (intptr_t)lv_event_get_user_data(e);
    lv_event_stop_bubbling(e);
    if (i < W.n) dialog(IC_TRASH, T.danger, "Forget this network?", W.ap[i].ssid, "Forget", "Cancel", do_forget, strdup(W.ap[i].ssid));
}
static void w_pick(lv_event_t *e)
{
    int i = (intptr_t)lv_event_get_user_data(e);
    if (i < 0) { sheet_join(NULL); return; }
    if (i >= W.n) return;
    if (W.ap[i].saved) plat_wifi_connect(W.ap[i].ssid, NULL);
    else if (!W.ap[i].secure) plat_wifi_connect(W.ap[i].ssid, "");
    else sheet_join(W.ap[i].ssid);
}
static void w_rescan(lv_event_t *e) { (void)e; plat_wifi_scan(); }
lv_obj_t *spinner(lv_obj_t *p, int s)
{
    lv_obj_t *a = lv_spinner_create(p);
    lv_obj_set_size(a, s, s);
    lv_obj_set_style_arc_width(a, 3, 0); lv_obj_set_style_arc_width(a, 3, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(a, COL(T.line), 0); lv_obj_set_style_arc_color(a, COL(T.accent), LV_PART_INDICATOR);
    return a;
}
static void w_fill(void)
{
    lv_obj_clean(w_list);
    if (W.state == NET_OFF) { caption(w_list, "Turn on Wi-Fi to see networks near you."); return; }
    if (W.state == NET_UNAVAILABLE) { caption(w_list, "The wireless chip isn't answering. Restart the device, then try again."); return; }
    if (W.state == NET_CONNECTED || W.state == NET_CONNECTING) {
        lv_obj_t *g = group(w_list);
        lv_obj_t *r = row(g, W.state == NET_CONNECTED ? IC_CHECK : IC_WIFI_HIGH, W.state == NET_CONNECTED ? 0x12A37A : 0x2F7BF6, W.ssid, W.state == NET_CONNECTED ? "Connected" : "Connecting", W.state == NET_CONNECTED ? w_current : NULL, NULL);
        if (W.state == NET_CONNECTING) lv_obj_align(spinner(r, 28), LV_ALIGN_RIGHT_MID, -20, 0); else value(r, "", true);
    }
    lv_obj_t *h = box(w_list, 0, 0, CW - 36, 34);
    lv_obj_t *l = txt(h, "Networks", fnt(F_CAP, true), T.text2); lv_obj_align(l, LV_ALIGN_BOTTOM_LEFT, 0, -2);
    if (W.scanning || W.state == NET_STARTING) lv_obj_align(spinner(h, 20), LV_ALIGN_BOTTOM_RIGHT, -2, -3);
    else { lv_obj_t *b = txt(h, IC_ARROWS_CLOCKWISE, &ic24, T.accent); lv_obj_align(b, LV_ALIGN_BOTTOM_RIGHT, 0, 0); tap(b, w_rescan, NULL); lv_obj_set_ext_click_area(b, 16); }
    lv_obj_t *g = group(w_list);
    int shown = 0;
    for (int i = 0; i < W.n; i++) {
        ap_t *a = &W.ap[i];
        if ((W.state == NET_CONNECTED || W.state == NET_CONNECTING) && !strcmp(a->ssid, W.ssid)) continue;
        lv_obj_t *r = row(g, NULL, 0, a->ssid, a->saved ? "Saved" : NULL, w_pick, (void *)(intptr_t)i);
        lv_obj_t *s = txt(r, wifi_icon(a->rssi), &ic24, T.text); lv_obj_align(s, LV_ALIGN_RIGHT_MID, -20, 0);
        if (a->secure) { s = txt(r, IC_LOCK_SIMPLE, &ic18, T.text2); lv_obj_align(s, LV_ALIGN_RIGHT_MID, -54, 0); }
        if (a->saved) { s = txt(r, IC_TRASH, &ic24, T.text2); lv_obj_align(s, LV_ALIGN_RIGHT_MID, -88, 0); tap(s, w_forget, (void *)(intptr_t)i); lv_obj_set_ext_click_area(s, 16); }
        shown++;
    }
    if (!shown) row(g, NULL, 0, W.scanning || W.state == NET_STARTING ? "Searching for networks" : "No networks found", NULL, NULL, NULL);
    value(row(g, NULL, 0, "Other network", NULL, w_pick, (void *)(intptr_t)-1), "", true);
}
static void t_wifi(void)
{
    plat_wifi_get(&W);
    if (W.rev == w_rev) return;
    w_rev = W.rev;
    lv_obj_t *b = lv_obj_get_parent(w_list);
    int y = lv_obj_get_scroll_y(b);
    w_fill();
    lv_obj_update_layout(b); lv_obj_scroll_to_y(b, y, LV_ANIM_OFF);
}
static void b_wifi(lv_obj_t *b)
{
    plat_wifi_get(&W);
    if (W.state == NET_ON || W.state == NET_CONNECTED) { plat_wifi_scan(); plat_wifi_get(&W); }
    w_rev = W.rev;
    lv_obj_t *g = group(b);
    toggle(row(g, IC_WIFI_HIGH, 0x2F7BF6, "Wi-Fi", NULL, NULL, NULL), W.state != NET_OFF && W.state != NET_UNAVAILABLE, w_sw, NULL);
    w_list = box(b, 0, 0, CW, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(w_list, LV_FLEX_FLOW_COLUMN); lv_obj_set_flex_align(w_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); lv_obj_set_style_pad_row(w_list, 8, 0);
    w_fill();
}

/* ============================================================== Bluetooth */
static bt_info_t B;
static lv_obj_t *t_list;
static uint32_t b_rev;
static const char *bt_icon(int k)
{
    static const char *I[] = { IC_BLUETOOTH, IC_HEADPHONES, IC_KEYBOARD, IC_MOUSE, IC_GAME_CONTROLLER, IC_WATCH, IC_DEVICE_MOBILE, IC_LAPTOP, IC_HEARTBEAT };
    return I[k % 9];
}
static void t_sw(lv_event_t *e) { plat_bt_enable(sw_on(e)); b_rev = 0; }
static bt_dev_t cur;
static void t_manage(bool ok, void *u) { (void)u; if (ok) plat_bt_forget(&cur); }
static void t_pick(lv_event_t *e)
{
    int i = (intptr_t)lv_event_get_user_data(e);
    if (i >= B.n || B.dev[i].busy) return;
    cur = B.dev[i];
    if (cur.connected) plat_bt_disconnect(&cur); else plat_bt_connect(&cur);
}
static void t_forget(lv_event_t *e)
{
    int i = (intptr_t)lv_event_get_user_data(e);
    if (i >= B.n) return;
    cur = B.dev[i];
    dialog(IC_TRASH, T.danger, "Forget this device?", cur.name, "Forget", "Cancel", t_manage, NULL);
}
static void t_scan(lv_event_t *e) { (void)e; plat_bt_scan(); }
static void t_rows(bool mine)
{
    lv_obj_t *g = NULL;
    for (int i = 0; i < B.n; i++) {
        bt_dev_t *d = &B.dev[i];
        if ((d->paired || d->connected) != mine) continue;
        if (!g) { if (mine) heading(t_list, "My devices"); g = group(t_list); }
        lv_obj_t *r = row(g, bt_icon(d->kind), mine ? 0x3558E8 : 0x66718A, d->name, NULL, t_pick, (void *)(intptr_t)i);
        if (d->busy) lv_obj_align(spinner(r, 28), LV_ALIGN_RIGHT_MID, -20, 0);
        else if (mine) {
            lv_obj_t *x = txt(r, IC_TRASH, &ic24, T.text2); lv_obj_align(x, LV_ALIGN_RIGHT_MID, -20, 0); tap(x, t_forget, (void *)(intptr_t)i); lv_obj_set_ext_click_area(x, 16);
            x = txt(r, d->connected ? "Connected" : "Not connected", fnt(F_CAP, false), d->connected ? T.ok : T.text2); lv_obj_align(x, LV_ALIGN_RIGHT_MID, -62, 0);
        }
    }
    if (!mine && !g) { g = group(t_list); row(g, NULL, 0, B.scanning ? "Searching for devices" : "No devices found", NULL, NULL, NULL); }
}
static void t_fill(void)
{
    lv_obj_clean(t_list);
    if (B.state == NET_OFF) { caption(t_list, "Turn on Bluetooth to find devices near you."); return; }
    if (B.state == NET_UNAVAILABLE) { caption(t_list, "Bluetooth isn't answering. Restart the device, then try again."); return; }
    if (B.state == NET_STARTING) { caption(t_list, "Starting Bluetooth."); return; }
    t_rows(true);
    lv_obj_t *h = box(t_list, 0, 0, CW - 36, 34);
    lv_obj_t *l = txt(h, "Other devices", fnt(F_CAP, true), T.text2); lv_obj_align(l, LV_ALIGN_BOTTOM_LEFT, 0, -2);
    if (B.scanning) lv_obj_align(spinner(h, 20), LV_ALIGN_BOTTOM_RIGHT, -2, -3);
    else { lv_obj_t *b = txt(h, IC_ARROWS_CLOCKWISE, &ic24, T.accent); lv_obj_align(b, LV_ALIGN_BOTTOM_RIGHT, 0, 0); tap(b, t_scan, NULL); lv_obj_set_ext_click_area(b, 16); }
    t_rows(false);
    caption(t_list, "Put the other device in pairing mode. Only Bluetooth Low Energy devices appear here.");
}
static void t_bt(void)
{
    plat_bt_get(&B);
    if (B.rev == b_rev) return;
    b_rev = B.rev;
    lv_obj_t *b = lv_obj_get_parent(t_list);
    int y = lv_obj_get_scroll_y(b);
    t_fill();
    lv_obj_update_layout(b); lv_obj_scroll_to_y(b, y, LV_ANIM_OFF);
}
static void b_bt(lv_obj_t *b)
{
    plat_bt_get(&B);
    if (B.state == NET_ON) { plat_bt_scan(); plat_bt_get(&B); }
    b_rev = B.rev;
    lv_obj_t *g = group(b);
    toggle(row(g, IC_BLUETOOTH, 0x3558E8, "Bluetooth", NULL, NULL, NULL), B.state == NET_ON || B.state == NET_STARTING, t_sw, NULL);
    t_list = box(b, 0, 0, CW, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(t_list, LV_FLEX_FLOW_COLUMN); lv_obj_set_flex_align(t_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); lv_obj_set_style_pad_row(t_list, 8, 0);
    t_fill();
}

/* ================================================================ Display */
static lv_obj_t *d_val;
static void d_bright(lv_event_t *e)
{
    cfg.brightness = lv_slider_get_value(lv_event_get_target_obj(e));
    plat_brightness(cfg.brightness);
    lv_label_set_text_fmt(d_val, "%d%%", cfg.brightness);
    if (lv_event_get_code(e) == LV_EVENT_RELEASED) plat_cfg_save();
}
static void d_flag(lv_event_t *e) { uint8_t *f = lv_event_get_user_data(e); *f = sw_on(e); refresh_later(); }
static void d_quiet(lv_event_t *e) { uint8_t *f = lv_event_get_user_data(e); *f = sw_on(e); plat_cfg_save(); }
static void later_t(lv_timer_t *t) { (void)t; refresh_later(); }
static void d_changed(void) { lv_timer_set_repeat_count(lv_timer_create(later_t, cfg.reduce_motion ? 10 : 300, NULL), 1); }   // let the highlight finish sliding first
static void d_accent(lv_event_t *e) { cfg.accent = (intptr_t)lv_event_get_user_data(e); refresh_later(); }
static void flip_go(bool ok, void *u) { (void)u; if (ok) { cfg.flip = !cfg.flip; plat_cfg_save(); plat_restart(); } }
static void d_flip(lv_event_t *e) { (void)e; dialog(IC_DEVICE_ROTATE, T.accent, "Rotate the screen?", "The picture turns upside down to suit how the device is mounted. It restarts to do this.", "Rotate", "Cancel", flip_go, NULL); }
static void reset_go(bool ok, void *u)
{
    (void)u; if (!ok) return;
    cfg.brightness = 80; cfg.mode = MODE_NIGHT; cfg.text_size = 1; cfg.contrast = 1; cfg.bold = cfg.reduce_motion = 0; cfg.timeout = 0; cfg.accent = 0; cfg.h24 = 1;
    plat_brightness(80); refresh_later();
}
static void d_reset(lv_event_t *e) { (void)e; dialog(IC_ARROWS_CLOCKWISE, T.accent, "Reset display settings?", "Brightness, colour and text go back to how they started. Your networks stay.", "Reset", "Cancel", reset_go, NULL); }
static void b_display(lv_obj_t *b)
{
    lv_obj_t *g = group(b), *r = box(g, 0, 0, CW, 116);
    lv_obj_t *l = txt(r, "Brightness", fnt(F_BODY, false), T.text); lv_obj_set_pos(l, 20, 14);
    d_val = txt(r, "", fnt(F_BODY, false), T.text2); lv_obj_align(d_val, LV_ALIGN_TOP_RIGHT, -20, 14); lv_label_set_text_fmt(d_val, "%d%%", cfg.brightness);
    lv_obj_t *s = lv_slider_create(r);
    lv_obj_remove_style_all(s);
    lv_obj_set_pos(s, 16, 56); lv_obj_set_size(s, CW - 32, 44);
    lv_slider_set_range(s, 5, 100); lv_slider_set_value(s, cfg.brightness, LV_ANIM_OFF);
    lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLL_CHAIN_HOR);
    lv_obj_set_style_radius(s, 16, 0); lv_obj_set_style_radius(s, 16, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s, COL(T.night ? 0x0B0E17 : 0xDCE2EC), 0); lv_obj_set_style_bg_opa(s, 255, 0);
    lv_obj_set_style_bg_color(s, COL(T.accent), LV_PART_INDICATOR); lv_obj_set_style_bg_opa(s, 255, LV_PART_INDICATOR);
    lv_obj_add_event_cb(s, d_bright, LV_EVENT_VALUE_CHANGED, NULL); lv_obj_add_event_cb(s, d_bright, LV_EVENT_RELEASED, NULL);
    l = txt(s, IC_SUN, &ic24, T.on_accent); lv_obj_align(l, LV_ALIGN_LEFT_MID, 12, 0);

    static const char *const M[] = { "Day", "Night", "Automatic" }, *const SZ[] = { "Small", "Default", "Large", "Largest" }, *const CO[] = { "Soft", "Standard", "High" }, *const TO[] = { "Never", "1 min", "5 min", "15 min", "30 min" };
    heading(b, "Appearance");
    g = group(b);
    segment(g, "Mode", M, 3, &cfg.mode, d_changed);
    r = row(g, NULL, 0, "Accent colour", NULL, NULL, NULL);
    static const uint32_t sw[] = { 0x4C93FF, 0xA585FF, 0xFF6BA6, 0xFF9447, 0x35D39A, 0x37C6E6 };
    for (int i = 0; i < 6; i++) {
        lv_obj_t *d = box(r, CW - 20 - (6 - i) * 46 + 8, 0, 34, 34);
        lv_obj_align(d, LV_ALIGN_RIGHT_MID, -18 - (5 - i) * 48, 0);
        bg(d, sw[i], 17); lv_obj_set_ext_click_area(d, 7);
        if (i == cfg.accent) { l = txt(d, IC_CHECK, &ic18, 0x0B1020); lv_obj_center(l); }
        tap(d, d_accent, (void *)(intptr_t)i);
    }
    caption(b, "Automatic uses night mode from 19:00 to 07:00.");
    heading(b, "Text");
    g = group(b);
    segment(g, "Text size", SZ, 4, &cfg.text_size, d_changed);
    segment(g, "Text contrast", CO, 3, &cfg.contrast, d_changed);
    toggle(row(g, NULL, 0, "Bold text", NULL, NULL, NULL), cfg.bold, d_flag, &cfg.bold);
    heading(b, "Screen");
    g = group(b);
    segment(g, "Turn screen off after", TO, 5, &cfg.timeout, plat_cfg_save);
    toggle(row(g, NULL, 0, "Reduce motion", "Shorter, simpler animations", NULL, NULL), cfg.reduce_motion, d_quiet, &cfg.reduce_motion);
    toggle(row(g, NULL, 0, "24-hour time", NULL, NULL, NULL), cfg.h24, d_quiet, &cfg.h24);
    value(row(g, NULL, 0, "Rotate 180\xC2\xB0", NULL, d_flip, NULL), "", true);
    g = group(b);
    r = row(g, NULL, 0, "Reset display settings", NULL, d_reset, NULL);
    lv_obj_set_style_text_color(lv_obj_get_child(r, 0), COL(T.danger), 0);
}

/* ================================================================ Version */
static lv_obj_t *v_btn, *v_msg, *v_bar;
static int v_last;
static void v_go(lv_event_t *e)
{
    (void)e; upd_info_t u; plat_upd_get(&u);
    if (u.state == UPD_AVAILABLE) plat_upd_install();
    else if (u.state == UPD_READY) plat_restart();
    else if (u.state != UPD_CHECKING && u.state != UPD_DOWNLOADING) plat_upd_check();
    v_last = -1;
}
static void t_version(void)
{
    upd_info_t u; plat_upd_get(&u);
    int k = u.state * 1000 + u.pct;
    if (k == v_last) return;
    v_last = k;
    char m[160];
    bool work = u.state == UPD_CHECKING || u.state == UPD_DOWNLOADING;
    switch (u.state) {
    case UPD_CHECKING: strcpy(m, "Checking for updates"); break;
    case UPD_CURRENT: strcpy(m, "You have the latest version."); break;
    case UPD_AVAILABLE: snprintf(m, sizeof m, "Version %s is available.%s%s", u.ver, u.msg[0] ? "\n" : "", u.msg); break;
    case UPD_DOWNLOADING: snprintf(m, sizeof m, "Downloading version %s, %d%%", u.ver, u.pct); break;
    case UPD_READY: strcpy(m, "The update is installed. Restart to use it."); break;
    case UPD_ERROR: lv_strlcpy(m, u.msg, sizeof m); break;
    default: m[0] = 0;
    }
    lv_label_set_text(v_msg, m);
    lv_obj_set_flag(v_msg, LV_OBJ_FLAG_HIDDEN, !m[0]);
    lv_obj_set_style_text_color(v_msg, COL(u.state == UPD_ERROR ? T.danger : T.text2), 0);
    lv_label_set_text(lv_obj_get_child(v_btn, 0), u.state == UPD_AVAILABLE ? "Download and install" : u.state == UPD_READY ? "Restart now" : u.state == UPD_ERROR ? "Try again" : "Check for update");
    lv_obj_set_state(v_btn, LV_STATE_DISABLED, work);
    lv_obj_set_flag(v_bar, LV_OBJ_FLAG_HIDDEN, u.state != UPD_DOWNLOADING);
    lv_bar_set_value(v_bar, u.pct, LV_ANIM_ON);
}
static void b_version(lv_obj_t *b)
{
    sys_info_t s; plat_sys_get(&s);
    lv_obj_t *g = group(b);
    lv_obj_set_style_pad_all(g, 22, 0); lv_obj_set_style_pad_row(g, 10, 0);
    lv_obj_set_flex_align(g, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    txt(g, OS_NAME, fnt(F_HEAD, true), T.text);
    txt(g, "Version " OS_VERSION, fnt(F_BODY, false), T.text2);
    v_btn = pill(g, "Check for update", true, v_go, NULL);
    v_msg = txt(g, "", fnt(F_BODY, false), T.text2);
    lv_obj_set_width(v_msg, CW - 60); lv_obj_set_style_text_align(v_msg, LV_TEXT_ALIGN_CENTER, 0);
    v_bar = lv_bar_create(g);
    lv_obj_remove_style_all(v_bar); lv_obj_set_size(v_bar, 360, 8);
    bg(v_bar, T.line, 4); lv_obj_set_style_bg_color(v_bar, COL(T.accent), LV_PART_INDICATOR); lv_obj_set_style_bg_opa(v_bar, 255, LV_PART_INDICATOR); lv_obj_set_style_radius(v_bar, 4, LV_PART_INDICATOR);
    v_last = -1; t_version();
    heading(b, "About");
    g = group(b);
    char m[40];
    value(row(g, NULL, 0, "Project by", NULL, NULL, NULL), "Haider \xC3\x97 Showaib", false);
    value(row(g, NULL, 0, "Built", NULL, NULL, NULL), s.built, false);
    value(row(g, NULL, 0, "Chip", NULL, NULL, NULL), s.chip, false);
    value(row(g, NULL, 0, "Wireless firmware", NULL, NULL, NULL), s.radio, false);
    value(row(g, NULL, 0, "ESP-IDF", NULL, NULL, NULL), s.idf, false);
    snprintf(m, sizeof m, "%u.%u MB free", (unsigned)(s.free_kb / 1024), (unsigned)(s.free_kb % 1024 * 10 / 1024));
    value(row(g, NULL, 0, "Memory", NULL, NULL, NULL), m, false);
    snprintf(m, sizeof m, "%u h %u min", (unsigned)(s.uptime_s / 3600), (unsigned)(s.uptime_s / 60 % 60));
    value(row(g, NULL, 0, "Running for", NULL, NULL, NULL), m, false);
}

const page_t PG_SETTINGS = { .title = "Settings", .build = b_settings }, PG_NETWORK = { .title = "Network", .build = b_network }, PG_WIFI = { .title = "Wi-Fi", .build = b_wifi, .tick = t_wifi },
    PG_BT = { .title = "Bluetooth", .build = b_bt, .tick = t_bt }, PG_DISPLAY = { .title = "Display", .build = b_display }, PG_VERSION = { .title = "Version", .build = b_version, .tick = t_version };

/* ================================================================= sheets */
static lv_obj_t *sh, *sh_name, *sh_pass, *sh_go, *sh_no, *sh_spin;
static char sh_ssid[33];
static bool sh_key;
static void sh_gone(lv_anim_t *a) { lv_obj_delete(a->var); }
void sheet_close(void)
{
    if (!sh) return;
    lv_obj_t *o = sh; sh = NULL; sh_name = sh_pass = NULL;
    kbd_close();
    anim(o, a_opa, 255, 0, 200, 0, sh_gone);
}
static void sh_work(bool on)
{
    if (!sh) return;
    lv_obj_set_state(sh_go, LV_STATE_DISABLED, on);
    lv_obj_set_flag(sh_spin, LV_OBJ_FLAG_HIDDEN, !on);
    lv_label_set_text(lv_obj_get_child(sh_go, 0), on ? "Joining" : sh_key ? "Pair" : "Join");
}
static void sh_submit(lv_event_t *e)
{
    (void)e;
    if (!sh || lv_obj_has_state(sh_go, LV_STATE_DISABLED)) return;
    const char *p = lv_textarea_get_text(sh_pass);
    if (sh_key) { if (strlen(p) != 6) { toast(IC_WARNING_CIRCLE, T.danger, "Enter the 6-digit code"); return; } plat_bt_passkey(atoi(p)); sheet_close(); return; }
    if (sh_name) { lv_strlcpy(sh_ssid, lv_textarea_get_text(sh_name), sizeof sh_ssid); if (!sh_ssid[0]) { toast(IC_WARNING_CIRCLE, T.danger, "Enter the network name"); return; } }
    if (p[0] && strlen(p) < 8) { toast(IC_WARNING_CIRCLE, T.danger, "Wi-Fi passwords have at least 8 characters"); return; }
    if (!p[0] && !sh_name) { toast(IC_WARNING_CIRCLE, T.danger, "Enter the password"); return; }
    kbd_close();
    sh_work(true);
    plat_wifi_connect(sh_ssid, p);
}
static void sh_cancel(lv_event_t *e) { (void)e; bool w = sh_go && lv_obj_has_state(sh_go, LV_STATE_DISABLED); if (sh_key) plat_bt_confirm(false); else if (w) plat_wifi_disconnect(); sheet_close(); }
static void sh_focus(lv_event_t *e) { if (sh && !lv_obj_has_state(sh_go, LV_STATE_DISABLED)) kbd_open(lv_event_get_target_obj(e), sh_key ? "Pair" : "Join", sh_submit); }
static void sheet_make(const char *title, bool name)
{
    if (sh) lv_obj_delete(sh);
    sh = box(lv_layer_top(), 0, 0, SW, SH);
    lv_obj_add_flag(sh, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(sh, lv_color_black(), 0); lv_obj_set_style_bg_opa(sh, 160, 0);
    int h = name ? 214 : 156;
    lv_obj_t *c = box(sh, 90, name ? 8 : 44, 620, h);
    bg(c, T.night ? 0x1B2133 : 0xFFFFFF, 24);
    sh_no = box(c, 14, 10, 110, 48);
    lv_obj_t *l = txt(sh_no, "Cancel", fnt(LV_MIN(F_BODY, 4 - cfg.text_size), false), T.accent); lv_obj_align(l, LV_ALIGN_LEFT_MID, 10, 0);
    tap(sh_no, sh_cancel, NULL);
    l = txt(c, title, fnt(LV_MIN(F_BODY, 4 - cfg.text_size), true), T.text);
    lv_obj_set_width(l, 340); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(fnt(LV_MIN(F_BODY, 4 - cfg.text_size), true)));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 20);
    sh_go = pill(c, sh_key ? "Pair" : "Join", true, sh_submit, NULL);
    lv_obj_set_height(sh_go, 42); lv_obj_set_style_min_width(sh_go, 96, 0); lv_obj_set_style_pad_hor(sh_go, 18, 0);
    lv_obj_align(sh_go, LV_ALIGN_TOP_RIGHT, -16, 13);
    int y = 76;
    sh_name = NULL;
    if (name) { sh_name = kbd_field(c, "Network name", false, 32); lv_obj_set_pos(sh_name, 20, y); lv_obj_set_width(sh_name, 580); lv_obj_add_event_cb(sh_name, sh_focus, LV_EVENT_CLICKED, NULL); y += 62; }
    sh_pass = kbd_field(c, sh_key ? "6-digit code" : name ? "Password (leave empty if open)" : "Password", !sh_key, sh_key ? 6 : 63);
    if (sh_key) lv_textarea_set_accepted_chars(sh_pass, "0123456789");
    lv_obj_set_pos(sh_pass, 20, y); lv_obj_set_width(sh_pass, 580);
    lv_obj_add_event_cb(sh_pass, sh_focus, LV_EVENT_CLICKED, NULL);
    sh_spin = spinner(c, 26); lv_obj_align(sh_spin, LV_ALIGN_TOP_RIGHT, -130, 21); lv_obj_add_flag(sh_spin, LV_OBJ_FLAG_HIDDEN);
    anim(sh, a_opa, 0, 255, 200, 0, NULL);
    anim(c, a_ty, -40, 0, 380, 0, NULL);
    kbd_open(name ? sh_name : sh_pass, sh_key ? "Pair" : "Join", sh_submit);
}
void sheet_join(const char *ssid)
{
    sh_key = false;
    lv_strlcpy(sh_ssid, ssid ? ssid : "", sizeof sh_ssid);
    sheet_make(ssid ? ssid : "Other network", ssid == NULL);
}
void sheet_passkey(const char *who) { char t[60]; sh_key = true; snprintf(t, sizeof t, "Pair %s", who); sheet_make(t, false); }
static void again(bool ok, void *u)
{
    (void)u;
    if (!sh) return;
    if (ok) kbd_open(sh_pass, "Join", sh_submit); else sheet_close();
}
static void retry_new(bool ok, void *u) { if (ok) sheet_join(u); free(u); }
static void confirm(bool ok, void *u) { (void)u; plat_bt_confirm(ok); }
static lv_obj_t *key_dlg;
static void key_gone(lv_event_t *e) { (void)e; key_dlg = NULL; }
/* A new version was found in the background: wait for a calm moment, then say so once */
static plat_ev_t upd_ev; static bool upd_wait;
static void upd_show(bool ok, void *u)
{
    (void)u;
    static const page_t *const C[2] = { &PG_SETTINGS, &PG_VERSION };
    if (!ok) return;
    if (top) page_open(&PG_VERSION); else { panel_close(); page_deep(C, 2); }
}
void upd_tick(void)
{
    if (!upd_wait || busy || sh || kbd_is_open() || dialog_any() || lv_display_get_inactive_time(NULL) < 1500) return;
    upd_wait = false;
    if (top && st[top - 1].pg == &PG_VERSION) return;       // already looking at it
    char m[160];
    snprintf(m, sizeof m, "Version %s is available.%s%s", upd_ev.who, upd_ev.msg[0] ? "\n" : "", upd_ev.msg);
    dialog(IC_DOWNLOAD_SIMPLE, T.accent, OS_NAME " update", m, "View", "Later", upd_show, NULL);
}
void sheets_event(const plat_ev_t *e)
{
    if (e->type == EV_UPDATE) { upd_ev = *e; upd_wait = true; return; }
    char m[120];
    if (e->type >= EV_BT_OK && key_dlg && e->type != EV_BT_SHOWKEY) lv_obj_delete(key_dlg);
    switch (e->type) {
    case EV_WIFI_OK:
        if (sh && !sh_key) sheet_close();
        snprintf(m, sizeof m, "Connected to %s", e->who); toast(IC_CHECK_CIRCLE, T.ok, m);
        break;
    case EV_WIFI_FAIL:
        sh_work(false);
        if (sh && !sh_key) dialog(IC_WARNING_CIRCLE, T.danger, "Couldn't connect", e->msg, "Try again", "Cancel", again, NULL);
        else dialog(IC_WARNING_CIRCLE, T.danger, "Couldn't connect", e->msg, "Enter password", "Close", retry_new, strdup(e->who));
        break;
    case EV_BT_OK: snprintf(m, sizeof m, "%s connected", e->who); toast(IC_BLUETOOTH_CONNECTED, T.ok, m); break;
    case EV_BT_FAIL: if (sh && sh_key) sheet_close(); dialog(IC_WARNING_CIRCLE, T.danger, "Couldn't pair", e->msg, "OK", NULL, NULL, NULL); break;
    case EV_BT_SHOWKEY:
        snprintf(m, sizeof m, "Type this code on %s:\n%06u", e->who, (unsigned)e->num);
        key_dlg = dialog(IC_BLUETOOTH, T.accent, "Pairing code", m, "Done", NULL, NULL, NULL);
        lv_obj_add_event_cb(key_dlg, key_gone, LV_EVENT_DELETE, NULL);
        break;
    case EV_BT_CONFIRM:
        snprintf(m, sizeof m, "Does %s show the code %06u?", e->who, (unsigned)e->num);
        dialog(IC_BLUETOOTH, T.accent, "Pair this device?", m, "Pair", "Cancel", confirm, NULL);
        break;
    case EV_BT_ENTERKEY: sheet_passkey(e->who); break;
    }
}
