// Remote: design a controller by dragging parts onto it, teach it signals, and use it. Same look as RoboStart: flat warm boxes, ink on color, big circles.
#include "ui.h"
#include "../remote/remote.h"
#include "../agents/agents.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
LV_FONT_DECLARE(fs_12) LV_FONT_DECLARE(fs_15) LV_FONT_DECLARE(fs_60)
#define AMB 0xFFAE00
#define INK 0x17130B
#define CRM 0xEDE6DB
#define TAU 0xC4BAB3
#define BLU 0x1C9AD6
#define CORAL 0xF2604D
#define GREEN 0x2FA866
#define MX 28
#define MW 744
#define MH 366
static const uint32_t PAL[5] = { AMB, CRM, TAU, BLU, CORAL };
static const char *const PI[] = { "", IC_POWER, IC_TELEVISION, IC_SPEAKER_HIGH, IC_SPEAKER_LOW, IC_SPEAKER_X, IC_HOUSE, IC_ARROW_U_UP_LEFT, IC_LIST, IC_CARET_UP, IC_CARET_DOWN, IC_SUN, IC_MOON, IC_MEGAPHONE, IC_PLAY, IC_PAUSE, IC_FAN, IC_LIGHTBULB, IC_STOP };
#define NPI ((int)(sizeof PI / sizeof *PI))
static const char *const CI[] = { IC_JOYSTICK, IC_TELEVISION, IC_LIGHTBULB, IC_CAR_PROFILE, IC_ROBOT };
static const struct { const char *name, *sub, *icon, *soon; uint32_t c; } LK[L_N] = {
    { "Infrared", "TVs, fans, light strips", IC_TELEVISION, NULL, AMB }, { "RF", "Your own car or robot", IC_CAR_PROFILE, "Design only", CORAL },
    { "Bluetooth", "Gadgets close by", IC_BLUETOOTH, "Design only", BLU }, { "Wi-Fi", "Things on your network", IC_WIFI_HIGH, "Design only", TAU } };
static const struct { const char *name, *icon; uint32_t c; rm_part_t p; } MENU[W_N] = {
    { "Arrows", IC_ARROWS_OUT_CARDINAL, AMB, { .type = W_PAD } }, { "Button", IC_HAND_TAP, CORAL, { .type = W_BTN, .col = 4, .size = 2, .name = "Button" } }, { "Numbers", IC_NUMPAD, CRM, { .type = W_NUM, .col = 1 } }, { "Switch", IC_TOGGLE_RIGHT, BLU, { .type = W_SWITCH } },
    { "Joystick", IC_JOYSTICK, AMB, { .type = W_STICK, .name = "Stick" } }, { "Slider", IC_SLIDERS_HORIZONTAL, TAU, { .type = W_SLIDE, .name = "Slider" } }, { "Value", IC_GAUGE, CRM, { .type = W_VALUE, .col = 1, .name = "Value" } } };

/* ================================================================= data */
static rm_t C; static int slot_ = -1; static bool open_ir; static ir_t *K; static int nk; static rm_t *all; static bool have[RM_MAX];
static void load_all(void) { if (!all) all = calloc(RM_MAX, sizeof *all); if (all) for (int i = 0; i < RM_MAX; i++) have[i] = rm_load(i, all + i); }
static bool pick(int s) { if (!K) K = malloc(RM_CODES * sizeof *K); if (!K || !rm_load(s, &C)) return false; slot_ = s; nk = LV_CLAMP(0, rm_load_codes(s, K), RM_CODES); return true; }
static void save(void) { if (slot_ >= 0) rm_save(slot_, &C); }

/* =============================================================== pieces */
static const lv_font_t *fit(int step, bool semi) { return fnt(LV_MIN(step, step + 1 - cfg.text_size), semi); }
static void set_text(lv_obj_t *l, const char *s) { if (l && strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }
static lv_obj_t *lab(lv_obj_t *p, int x, int y, int w, const char *s, const lv_font_t *f, uint32_t c) { lv_obj_t *l = txt(p, s, f, c); lv_obj_set_pos(l, x, y); if (w) lv_obj_set_width(l, w); return l; }
static void one_line(lv_obj_t *l, int w, const lv_font_t *f) { lv_obj_set_width(l, w); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(f)); }
static void press_col(lv_obj_t *o, uint32_t c) { lv_obj_set_style_bg_color(o, lv_color_mix(COL(INK), COL(c), 40), LV_STATE_PRESSED); }
static lv_obj_t *big(lv_obj_t *p, int x, int y, int w, const char *s, uint32_t c, uint32_t t, lv_event_cb_t cb, void *u)
{
    lv_obj_t *b = box(p, x, y, w, 56); bg(b, c, 28); lv_obj_set_style_bg_color(b, lv_color_mix(COL(t), COL(c), 40), LV_STATE_PRESSED);
    lv_obj_t *l = txt(b, s, fit(F_BODY, true), t); lv_obj_center(l); tap(b, cb, u); return b;
}
static lv_obj_t *frame(lv_obj_t *b) { lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_style_pad_all(b, 0, 0); return box(b, 0, 0, MW, MH); }
static lv_obj_t *dot(lv_obj_t *p, int cx, int cy, int d, uint32_t c) { lv_obj_t *o = box(p, cx - d / 2, cy - d / 2, d, d); bg(o, c, d / 2); return o; }
static lv_obj_t *mark(lv_obj_t *p, int cx, int cy, const char *s, const lv_font_t *f, uint32_t c) { lv_obj_t *l = txt(p, s, f, c); lv_obj_update_layout(l); lv_obj_set_pos(l, cx - lv_obj_get_width(l) / 2, cy - lv_obj_get_height(l) / 2); return l; }
static void tag(lv_obj_t *p, const char *s) { lv_obj_t *z = box(p, 0, 10, LV_SIZE_CONTENT, 24); lv_obj_set_align(z, LV_ALIGN_TOP_RIGHT); lv_obj_set_x(z, -10); bg(z, INK, 12); lv_obj_set_style_pad_hor(z, 10, 0); lv_obj_t *l = txt(z, s, &fs_12, 0xFFFFFF); lv_obj_set_align(l, LV_ALIGN_LEFT_MID); }
static void corner(lv_obj_t *b, const char *icon, const char *s, lv_event_cb_t cb)      // a button at the right end of the title bar
{
    lv_obj_t *k = box(lv_obj_get_parent(b), 0, 43, LV_SIZE_CONTENT, 44); lv_obj_set_align(k, LV_ALIGN_TOP_RIGHT); lv_obj_set_x(k, -MX); bg(k, T.row, 22); lv_obj_set_style_bg_color(k, COL(T.row_press), LV_STATE_PRESSED); lv_obj_set_style_pad_hor(k, 16, 0);
    lv_obj_set_flex_flow(k, LV_FLEX_FLOW_ROW); lv_obj_set_flex_align(k, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); lv_obj_set_style_pad_column(k, 8, 0); txt(k, icon, &ic24, AMB); txt(k, s, fit(F_BODY, true), T.text); tap(k, cb, NULL);
}

/* ===================================================== drawing one part */
typedef struct { lv_obj_t *o, *a, *b, *l; int w, h; } look_t;      // o: the whole part. a, b: what moves or lights up. l: its text
static uint32_t dark(uint32_t c) { return lv_color_to_u32(lv_color_mix(COL(INK), COL(c), 70)) & 0xFFFFFF; }
static const lv_font_t *icon_for(int s) { return s >= 110 ? &ic56 : s >= 56 ? &ic32 : s >= 38 ? &ic24 : &ic18; }
static const lv_font_t *text_for(int w, const char *s, bool big_) { static const lv_font_t *f[] = { NULL, &fs_15, &fs_12 }; f[0] = big_ ? fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true) : &fs_15; for (int i = 0; i < 3; i++) { lv_point_t z; lv_text_get_size(&z, s, f[i], 0, 0, LV_COORD_MAX, 0); if (z.x <= w) return f[i]; } return &fs_12; }
static void face(lv_obj_t *o, int w, int h, const rm_part_t *p, bool play)       // icon, words or both
{
    bool ic = p->icon && p->icon < NPI; int m = LV_MIN(w, h); lv_obj_t *l;
    if (ic && (p->size != 2 || !p->name[0])) { l = txt(o, PI[p->icon], icon_for(m), INK); lv_obj_center(l); return; }
    const lv_font_t *f = text_for(w - (p->size == 1 ? 24 : 12), p->name, play);
    if (ic) { l = txt(o, PI[p->icon], play ? &ic32 : &ic24, INK); lv_obj_align(l, LV_ALIGN_CENTER, 0, -m / 9); l = txt(o, p->name, f, INK); lv_obj_align(l, LV_ALIGN_CENTER, 0, m / 5); return; }
    l = txt(o, p->name, f, INK); lv_obj_set_style_max_width(l, w - 8, 0); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_style_max_height(l, lv_font_get_line_height(f), 0); lv_obj_center(l);
}
static look_t part(lv_obj_t *par, const rm_part_t *p, int cw, int ch, bool play)
{
    int gw, gh; rm_size(p, &gw, &gh); int w = gw * cw, h = gh * ch, m = LV_MIN(w, h) - (play ? 10 : 8), cx = w / 2, cy = h / 2; uint32_t c = PAL[p->col]; look_t k = { .w = w, .h = h };
    lv_obj_t *o = k.o = box(par, p->x * cw, p->y * ch, w, h);
    switch (p->type) {
    case W_PAD: {
        dot(o, cx, cy, m, c); int r = m / 2 - m / 8; const lv_font_t *f = m > 160 ? &ic32 : &ic24; k.a = dot(o, cx, cy, m, INK); lv_obj_set_style_opa(k.a, 0, 0); lv_obj_set_size(k.a, m / 3, m / 3); lv_obj_set_style_radius(k.a, m / 6, 0);
        mark(o, cx, cy - r, IC_CARET_UP, f, INK); mark(o, cx, cy + r, IC_CARET_DOWN, f, INK); mark(o, cx - r, cy, IC_CARET_LEFT, f, INK); mark(o, cx + r, cy, IC_CARET_RIGHT, f, INK);
        k.b = dot(o, cx, cy, m * 38 / 100, INK); k.l = txt(k.b, "OK", m > 160 ? fit(F_BODY, true) : &fs_15, 0xFFFFFF); lv_obj_center(k.l); break; }
    case W_BTN: { int bw = p->size == 1 ? w - 8 : m, bh = p->size == 1 ? h - 8 : m; k.a = box(o, cx - bw / 2, cy - bh / 2, bw, bh); bg(k.a, c, bh / 2); face(k.a, bw, bh, p, play); break; }
    case W_NUM: {
        lv_obj_t *q = box(o, 3, 3, w - 6, h - 6); bg(q, play ? T.row : T.night ? 0x262D40 : 0xD6DEE9, play ? 30 : 20); k.a = q; int a = (w - 6) / 3, b = (h - 6) / 4, d = LV_MIN(a, b) - (play ? 6 : 5);
        for (int i = 0; i < 10; i++) { int x = i == 9 ? 1 : i % 3, y = i == 9 ? 3 : i / 3; char s[2] = { i == 9 ? '0' : '1' + i, 0 }; lv_obj_t *z = dot(q, a * x + a / 2, b * y + b / 2, d, c), *l = txt(z, s, play ? fnt(F_BODY, true) : &fs_15, INK); lv_obj_center(l); } break; }
    case W_SWITCH: { int tw = w - (play ? 20 : 14), th = LV_MIN(h - (play ? 12 : 10), tw / 2); k.a = box(o, cx - tw / 2, cy - th / 2, tw, th); bg(k.a, play ? (T.night ? 0x323A50 : 0xCBD3E0) : c, th / 2); k.b = box(k.a, play ? 5 : tw - th + 5, 5, th - 10, th - 10); bg(k.b, 0xFFFFFF, th / 2); break; }
    case W_STICK: { k.a = dot(o, cx, cy, m, play ? (T.night ? 0x262D40 : 0xD0D8E4) : (T.night ? 0x2C3449 : 0xCBD3E0)); lv_obj_t *q = dot(o, cx, cy, m * 78 / 100, T.night ? 0x1B2133 : 0xE2E8F1); (void)q; k.b = dot(o, cx, cy, m * 46 / 100, c); q = dot(k.b, m * 23 / 100, m * 23 / 100, m * 26 / 100, dark(c)); lv_obj_set_style_bg_opa(q, 70, 0); break; }
    case W_SLIDE: { bool v = gh > gw; int len = (v ? h : w) - 16, t = play ? 18 : 14, d = play ? 48 : 34; uint32_t tr = T.night ? 0x323A50 : 0xCBD3E0;
        lv_obj_t *q = v ? box(o, cx - t / 2, 8, t, len) : box(o, 8, cy - t / 2, len, t); bg(q, tr, t / 2); k.a = v ? box(o, cx - t / 2, 8 + len / 2, t, len / 2) : box(o, 8, cy - t / 2, len / 2, t); bg(k.a, c, t / 2); k.b = dot(o, cx, cy, d, c); lv_obj_set_style_border_width(k.b, 5, 0); lv_obj_set_style_border_color(k.b, COL(T.bg), 0); break; }
    default: { k.a = box(o, 4, 4, w - 8, h - 8); bg(k.a, play ? T.row : T.night ? 0x262D40 : 0xD6DEE9, 18); int s = p->size; k.l = txt(k.a, "\xE2\x80\x93", s ? fnt(F_BIG, true) : play ? fnt(F_BODY, true) : &fs_15, T.text); lv_obj_align(k.l, LV_ALIGN_CENTER, 0, s ? -12 : -8); lv_obj_t *l = txt(k.a, p->name, s && play ? fit(F_CAP, false) : &fs_12, T.text2); lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, s ? -12 : -5); }
    }
    return k;
}
static bool taught(const rm_part_t *p) { for (int i = 0; i < rm_acts(p->type); i++) if (!p->code[i]) return false; return true; }

/* ============================================== making and changing one */
enum { V_LINK, V_KIND, V_EDIT, V_TEACH, V_NAME, V_WIRE };
static struct { int v, link, sel, act, naming; bool fresh, from_play; } M; // naming: 0 a part, 1 the controller
static void go_async(void *u) { (void)u; bool f = M.fresh; M.fresh = false; if (page_top(&PG_REMOTE_MAKE)) page_swap(0, f); }
static void ear(bool on) { if (on && !open_ir) { open_ir = plat_ir_open(); if (!open_ir) toast(IC_WARNING_CIRCLE, T.danger, plat_ir_problem() ? plat_ir_problem() : "Infrared couldn't be started"); } if (open_ir) plat_ir_listen(on); }
static void view(int v) { if (M.v == V_TEACH && v != V_TEACH) { plat_ir_listen(false); rm_tidy(&C, K, &nk); rm_save_codes(slot_, K, nk); save(); } M.fresh = v != M.v; M.v = v; kbd_close(); lv_async_call(go_async, NULL); }

/* ---- 1: how does it talk? ---- */
static void link_cb(lv_event_t *e) { M.link = (intptr_t)lv_event_get_user_data(e); view(V_KIND); }
static void v_link(lv_obj_t *f)
{
    for (int i = 0; i < L_N; i++) {
        lv_obj_t *o = box(f, i * 189, 0, 177, 262); bg(o, LK[i].c, 30); press_col(o, LK[i].c); dot(o, 88, 104, 124, i == 3 ? 0xD9D1CB : i == 2 ? 0x55B4E2 : i == 1 ? 0xF58A7B : 0xFFCE66); mark(o, 88, 104, LK[i].icon, &ic56, INK);
        lab(o, 18, 178, 150, LK[i].name, fit(F_SUB, true), INK); lab(o, 18, 210, 150, LK[i].sub, &fs_15, INK); if (LK[i].soon) tag(o, LK[i].soon); tap(o, link_cb, (void *)(intptr_t)i); if (page_entering) enter_up(o, i);
    }
    lv_obj_t *n = box(f, 0, 274, MW, 92); bg(n, T.row, 26); mark(n, 44, 46, IC_INFO, &ic32, AMB);
    lab(n, 80, 18, MW - 100, "Infrared works now. The other three can be designed and tried on the screen; sending comes in a later version.", fit(F_CAP, false), T.text);
}
/* ---- 2: a head start ---- */
static void kind_cb(lv_event_t *e)
{
    int k = (intptr_t)lv_event_get_user_data(e), s = 0; load_all(); while (s < RM_MAX && have[s]) s++;
    if (s == RM_MAX) { toast(IC_INFO, T.accent, "There is room for 7 controllers. Delete one first."); return; }
    rm_t n; rm_template(&n, M.link, k); rm_save(s, &n); rm_save_codes(s, NULL, 0); if (!pick(s)) { toast(IC_WARNING_CIRCLE, T.danger, "Not enough memory"); return; }
    M.sel = -1; view(V_EDIT);
}
static void v_kind(lv_obj_t *f)
{
    static const uint32_t CC[3] = { AMB, CRM, BLU };
    for (int i = 0; i < 3; i++) {
        int k = (i + 1) % 3; lv_obj_t *o = box(f, i * 252, 0, 240, MH); bg(o, CC[i], 30); press_col(o, CC[i]); tap(o, kind_cb, (void *)(intptr_t)k); if (page_entering) enter_up(o, i);
        lv_obj_t *z = box(o, 14, 26, 212, 212); bg(z, k ? T.bg : CC[i], 24);
        if (k) { rm_t t; rm_template(&t, M.link, k); lv_obj_t *q = box(z, 7, 58, 198, 96); for (int j = 0; j < t.n; j++) { int w, h; rm_size(t.p + j, &w, &h); lv_obj_t *d = box(q, t.p[j].x * 33 / 2 + 1, t.p[j].y * 16 + 1, w * 33 / 2 - 2, h * 16 - 2); bg(d, PAL[t.p[j].col], t.p[j].type == W_NUM || t.p[j].type == W_VALUE ? 5 : LV_MIN(w * 33 / 2, h * 16) / 2); } }
        else { dot(z, 106, 106, 150, 0x55B4E2); mark(z, 106, 106, IC_PLUS, &ic56, INK); }
        lab(o, 20, MH - 104, 200, k ? rm_template_name(M.link, k) : "Empty", fit(F_SUB, true), INK); lab(o, 20, MH - 70, 200, k ? "Ready-made. Change anything" : "Start with nothing", &fs_15, INK);
    }
}

/* ---- 3: the designer ---- */
#define CW 46
#define CH 45
#define EW (GW * CW)
#define EH (GH * CH)
static lv_obj_t *ground, *shade, *ghost, *bin, *root_; static struct { int from; rm_part_t p; bool on, moved, ok, out; lv_point_t start; int dx, dy; } D;      // from: -1 the menu, else the part that is moved
static void edit_build(lv_obj_t *f);
static void redo(void) { M.fresh = false; lv_async_call(go_async, NULL); }
static void gone_cb(lv_event_t *e) { (void)e; ground = shade = ghost = bin = root_ = NULL; D.on = false; }
static void drag_begin(void)
{
    D.on = D.moved = true; rm_part_t g = D.p; g.x = g.y = 0; ghost = part(root_, &g, CW, CH, false).o; lv_obj_set_style_opa(ghost, 215, 0); int w, h; rm_size(&D.p, &w, &h); shade = box(ground, 0, 0, w * CW, h * CH); bg(shade, AMB, 16); lv_obj_set_style_bg_opa(shade, 90, 0); lv_obj_move_to_index(shade, 0); lv_obj_add_flag(shade, LV_OBJ_FLAG_HIDDEN);
    if (D.from >= 0) lv_obj_remove_flag(bin, LV_OBJ_FLAG_HIDDEN);
}
static void drag_to(lv_point_t p)
{
    lv_area_t a; lv_obj_get_coords(root_, &a); int x = p.x - a.x1 - D.dx, y = p.y - a.y1 - D.dy; lv_obj_set_pos(ghost, x, y); int w, h; rm_size(&D.p, &w, &h);
    int cx = p.x - a.x1, cy = p.y - a.y1; bool over = cx < EW + 6 && cy < EH + 20 && cx > -10; D.out = cx > EW + 12; D.ok = false;
    if (over) { rm_part_t q = D.p; q.x = LV_CLAMP(0, (x + CW / 2) / CW, GW - w); q.y = LV_CLAMP(0, (y + CH / 2) / CH, GH - h); if (rm_place(&C, D.from, &q)) { D.ok = true; D.p.x = q.x; D.p.y = q.y; lv_obj_set_pos(shade, q.x * CW, q.y * CH); } }
    lv_obj_set_flag(shade, LV_OBJ_FLAG_HIDDEN, !D.ok); if (D.from >= 0) lv_obj_set_style_bg_opa(bin, D.out ? 255 : 215, 0);
}
static void add_part(void)
{
    if (C.n == RM_PARTS) { toast(IC_INFO, T.accent, "A controller holds up to 16 parts"); return; }
    C.p[C.n] = D.p; M.sel = C.n++; save();
}
static void remove_part(int i) { if (i < 0 || i >= C.n) return; memmove(C.p + i, C.p + i + 1, (C.n - 1 - i) * sizeof *C.p); C.n--; M.sel = -1; rm_tidy(&C, K, &nk); rm_save_codes(slot_, K, nk); save(); }
static void drag_cb(lv_event_t *e)
{
    lv_event_code_t c = lv_event_get_code(e); int id = (intptr_t)lv_event_get_user_data(e); lv_point_t p; lv_indev_get_point(lv_indev_active(), &p); lv_area_t a;
    if (c == LV_EVENT_PRESSED) {
        D.on = D.moved = D.ok = D.out = false; D.start = p; lv_obj_get_coords(lv_event_get_target_obj(e), &a); int w, h;
        if (id >= 100) { D.from = -1; D.p = MENU[id - 100].p; rm_size(&D.p, &w, &h); D.dx = w * CW / 2; D.dy = h * CH / 2; } else { D.from = id; D.p = C.p[id]; D.dx = p.x - a.x1; D.dy = p.y - a.y1; }
    } else if (c == LV_EVENT_PRESSING) {
        if (D.from < 0 && !rm_works(C.link, D.p.type)) return;
        if (!D.on && !D.moved && abs(p.x - D.start.x) + abs(p.y - D.start.y) > 12) { drag_begin(); if (D.from >= 0) lv_obj_set_style_opa(lv_event_get_target_obj(e), 50, 0); }
        if (D.on) drag_to(p);
    } else if (c == LV_EVENT_RELEASED || c == LV_EVENT_PRESS_LOST) {
        if (!D.on && !D.moved && c == LV_EVENT_RELEASED) {                                    // only a tap
            if (D.from >= 0) M.sel = M.sel == D.from ? -1 : D.from;
            else if (!rm_works(C.link, D.p.type)) { toast(IC_INFO, T.accent, "Infrared sends single signals, so this one needs RF, Bluetooth or Wi-Fi"); return; }
            else { D.p.x = GW / 2; D.p.y = GH / 2; if (rm_place(&C, -1, &D.p)) add_part(); else toast(IC_INFO, T.accent, "There is no room left. Move or remove something."); }
            redo(); return;
        }
        if (!D.on) return;
        D.on = false;
        if (D.from < 0) { if (D.ok) add_part(); else if (!D.out) toast(IC_INFO, T.accent, "There is no room for it there"); }
        else if (D.out) remove_part(D.from); else if (D.ok) { C.p[D.from].x = D.p.x; C.p[D.from].y = D.p.y; M.sel = D.from; save(); }
        redo();
    }
}
static void draggable(lv_obj_t *o, int id) { lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK); lv_obj_remove_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_SCROLL_CHAIN); static const lv_event_code_t E[] = { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST }; for (int i = 0; i < 4; i++) lv_obj_add_event_cb(o, drag_cb, E[i], (void *)(intptr_t)id); }
static void none_cb(lv_event_t *e) { (void)e; if (M.sel >= 0) { M.sel = -1; redo(); } }
static void col_cb(lv_event_t *e) { if (M.sel < 0) return; C.p[M.sel].col = (intptr_t)lv_event_get_user_data(e); save(); redo(); }
static void size_cb(lv_event_t *e)
{
    (void)e; if (M.sel < 0) return;
    rm_part_t q = C.p[M.sel]; int n = rm_sizes(q.type);
    for (int i = 1; i < n; i++) { rm_part_t t = q; t.size = (q.size + i) % n; int w, h; rm_size(&t, &w, &h); t.x = LV_MIN(t.x, GW - w); t.y = LV_MIN(t.y, GH - h); if (rm_place(&C, M.sel, &t)) { C.p[M.sel] = t; save(); redo(); return; } }
    toast(IC_INFO, T.accent, n > 1 ? "There is no room for another size" : "This one has only one size");
}
static void del_cb(lv_event_t *e) { (void)e; remove_part(M.sel); redo(); }
static void name_cb(lv_event_t *e) { M.naming = (intptr_t)lv_event_get_user_data(e); view(V_NAME); }
static void teach_cb(lv_event_t *e) { (void)e; if (M.sel < 0) return; M.act = 0; for (int i = 0; i < rm_acts(C.p[M.sel].type); i++) if (!C.p[M.sel].code[i]) { M.act = i; break; } view(V_TEACH); }
static bool made_from_edit;
static void play_cb(lv_event_t *e) { (void)e; if (M.from_play) page_back(); else { made_from_edit = true; page_open(&PG_REMOTE_PLAY); } }
static void gone_yes(bool ok, void *u) { (void)u; if (!ok || slot_ < 0) return; rm_t z = { 0 }; rm_save(slot_, &z); rm_save_codes(slot_, NULL, 0); slot_ = -1; C = z; toast(IC_CHECK_CIRCLE, T.ok, "Deleted"); page_back(); }
static void kill_cb(lv_event_t *e) { (void)e; char b[90]; snprintf(b, sizeof b, "\"%s\" and the signals it learned will be gone.", C.name); dialog(IC_TRASH, T.danger, "Delete this controller?", b, "Delete", "Keep it", gone_yes, NULL); }
static lv_obj_t *round_btn(lv_obj_t *p, int x, int y, const char *icon, uint32_t c, uint32_t t, lv_event_cb_t cb) { lv_obj_t *o = box(p, x, y, 52, 52); bg(o, c, 26); press_col(o, c); lv_obj_t *l = txt(o, icon, &ic24, t); lv_obj_center(l); tap(o, cb, NULL); return o; }
static void v_edit(lv_obj_t *f)
{
    root_ = f; lv_obj_add_event_cb(f, gone_cb, LV_EVENT_DELETE, NULL);
    lv_obj_t *g = ground = box(f, 0, 0, EW, EH); bg(g, T.row, 26); lv_obj_add_flag(g, LV_OBJ_FLAG_CLICKABLE); lv_obj_add_event_cb(g, none_cb, LV_EVENT_CLICKED, NULL);
    for (int y = 1; y < GH; y++) for (int x = 1; x < GW; x++) { lv_obj_t *d = dot(g, x * CW, y * CH, 4, T.text2); lv_obj_set_style_bg_opa(d, 70, 0); }
    if (!C.n) { lv_obj_t *l = txt(g, "Drag a part here", fit(F_SUB, true), T.text2); lv_obj_align(l, LV_ALIGN_CENTER, 0, 0); }
    for (int i = 0; i < C.n; i++) {
        look_t k = part(g, C.p + i, CW, CH, false); draggable(k.o, i);
        if (i == M.sel) { lv_obj_t *s = box(k.o, 0, 0, k.w, k.h); lv_obj_set_style_radius(s, 16, 0); lv_obj_set_style_border_width(s, 3, 0); lv_obj_set_style_border_color(s, COL(T.night ? 0xFFFFFF : INK), 0); }
        else if (C.link == L_IR && !taught(C.p + i)) { lv_obj_t *d = dot(k.o, k.w - 11, 11, 14, CORAL); lv_obj_set_style_border_width(d, 2, 0); lv_obj_set_style_border_color(d, COL(T.row), 0); }
    }
    for (int i = 0; i < W_N; i++) {                      // the menu
        lv_obj_t *o = box(f, EW + 12 + i % 2 * 93, i / 2 * 93, 87, 87); bool can = rm_works(C.link, i); bg(o, MENU[i].c, 22); press_col(o, MENU[i].c); if (!can) lv_obj_set_style_opa(o, 70, 0);
        lv_obj_t *l = txt(o, MENU[i].icon, &ic32, INK); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 15); l = txt(o, MENU[i].name, &fs_15, INK); lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, -10); draggable(o, 100 + i);
    }
    lv_obj_t *o = box(f, EW + 12 + 93, 279, 87, 87); bg(o, T.row, 22); char s[12]; snprintf(s, sizeof s, "%d", RM_PARTS - C.n); lv_obj_t *l = txt(o, s, fnt(F_SUB, true), T.text); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 16); l = txt(o, "left", &fs_15, T.text2); lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, -10);
    bin = box(f, EW + 12, 0, 180, MH); bg(bin, CORAL, 26); mark(bin, 90, 160, IC_TRASH, &ic56, INK); mark(bin, 90, 222, "Drop to remove", &fs_15, INK); lv_obj_add_flag(bin, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *b = box(f, 0, EH + 12, EW, MH - EH - 12); bg(b, T.row, 26); int hh = MH - EH - 12, y = (hh - 52) / 2; const lv_font_t *ft = fit(F_BODY, true);
    if (M.sel >= 0 && M.sel < C.n) {
        const rm_part_t *p = C.p + M.sel; bool nm = p->type == W_BTN || p->type == W_STICK || p->type == W_SLIDE || p->type == W_VALUE; int x = 14;
        o = box(b, x, y, 134, 52); if (nm) { bg(o, T.night ? 0x2C3449 : 0xD6DEE9, 26); lv_obj_set_style_bg_color(o, COL(T.row_press), LV_STATE_PRESSED); tap(o, name_cb, (void *)0); l = txt(o, IC_PENCIL_SIMPLE, &ic18, AMB); lv_obj_align(l, LV_ALIGN_LEFT_MID, 14, 0); }
        const char *nn = nm ? p->name : MENU[p->type].name; l = txt(o, nn[0] ? nn : "Name", &fs_15, T.text); one_line(l, nm ? 84 : 120, &fs_15); lv_obj_align(l, LV_ALIGN_LEFT_MID, nm ? 38 : 6, 0);
        for (int i = 0; i < 5; i++) { lv_obj_t *d = dot(b, 172 + i * 38, hh / 2, i == p->col ? 34 : 26, PAL[i]); if (i == p->col) { lv_obj_set_style_border_width(d, 3, 0); lv_obj_set_style_border_color(d, COL(T.text), 0); } lv_obj_set_ext_click_area(d, 8); tap(d, col_cb, (void *)(intptr_t)i); }
        round_btn(b, 352, y, IC_RESIZE, T.night ? 0x2C3449 : 0xD6DEE9, T.text, size_cb);
        if (C.link == L_IR) { o = box(b, 412, y, 74, 52); bg(o, AMB, 26); press_col(o, AMB); l = txt(o, "Teach", &fs_15, INK); lv_obj_center(l); tap(o, teach_cb, NULL); }
        round_btn(b, 492, y, IC_TRASH, T.night ? 0x2C3449 : 0xD6DEE9, T.danger, del_cb);
    } else {
        o = box(b, 14, y, 226, 52); bg(o, T.night ? 0x2C3449 : 0xD6DEE9, 26); lv_obj_set_style_bg_color(o, COL(T.row_press), LV_STATE_PRESSED); tap(o, name_cb, (void *)1); l = txt(o, IC_PENCIL_SIMPLE, &ic24, AMB); lv_obj_align(l, LV_ALIGN_LEFT_MID, 16, 0); l = txt(o, C.name, ft, T.text); one_line(l, 164, ft); lv_obj_align(l, LV_ALIGN_LEFT_MID, 48, 0);
        round_btn(b, 252, y, IC_TRASH, T.night ? 0x2C3449 : 0xD6DEE9, T.danger, kill_cb);
        o = box(b, EW - 14 - 206, y, 206, 52); bg(o, AMB, 26); press_col(o, AMB); l = txt(o, "Play", ft, INK); lv_obj_align(l, LV_ALIGN_CENTER, 14, 0); l = txt(o, IC_PLAY, &ic24, INK); lv_obj_align(l, LV_ALIGN_CENTER, -28, 0); tap(o, play_cb, NULL);
    }
}

/* ---- 4: learning signals from the old remote ---- */
static lv_obj_t *ring[3], *say_, *say2_; static uint32_t got_at; static int bad_n;
static void act_cb(lv_event_t *e) { M.act = (intptr_t)lv_event_get_user_data(e); got_at = 0; bad_n = 0; C.p[M.sel].code[M.act] ? plat_ir_listen(false) : ear(true); redo(); }
static void again_cb(lv_event_t *e) { (void)e; C.p[M.sel].code[M.act] = 0; got_at = 0; bad_n = 0; ear(true); redo(); }
static void test_cb(lv_event_t *e) { (void)e; int k = C.p[M.sel].code[M.act]; if (!k || k > nk) return; plat_ir_listen(false); if (!open_ir) ear(true); plat_ir_listen(false); plat_ir_press(K + k - 1); plat_ir_release(); toast(IC_BROADCAST, AMB, "Sent. Did your device react?"); }
static void done_cb(lv_event_t *e) { (void)e; view(V_EDIT); }
static void wire_cb(lv_event_t *e) { (void)e; view(V_WIRE); }
static void a_ring(void *o, int32_t v) { int d = 120 + v * 150 / 1000; lv_obj_set_size(o, d, d); lv_obj_set_style_radius(o, d / 2, 0); lv_obj_set_pos(o, 160 - d / 2, 134 - d / 2); lv_obj_set_style_border_opa(o, 255 - v * 255 / 1000, 0); }
static void ring_gone(lv_event_t *e) { (void)e; for (int i = 0; i < 3; i++) ring[i] = NULL; say_ = say2_ = NULL; }
static void v_teach(lv_obj_t *f)
{
    if (M.sel < 0 || M.sel >= C.n) { view(V_EDIT); return; }
    const rm_part_t *p = C.p + M.sel; int n = rm_acts(p->type); if (M.act >= n) M.act = 0;
    bool has = p->code[M.act]; char s[64]; lv_obj_add_event_cb(f, ring_gone, LV_EVENT_DELETE, NULL);
    lv_obj_t *a = box(f, 0, 0, 320, MH), *l; bg(a, has ? AMB : CRM, 30);
    if (!has) for (int i = 0; i < 3; i++) { lv_obj_t *o = ring[i] = box(a, 0, 0, 10, 10); lv_obj_set_style_border_width(o, 6, 0); lv_obj_set_style_border_color(o, COL(CORAL), 0); a_ring(o, i * 330); if (!cfg.reduce_motion) { lv_anim_t q; lv_anim_init(&q); lv_anim_set_var(&q, o); lv_anim_set_exec_cb(&q, a_ring); lv_anim_set_values(&q, 0, 1000); lv_anim_set_duration(&q, 2100); lv_anim_set_delay(&q, i * 700); lv_anim_set_repeat_count(&q, LV_ANIM_REPEAT_INFINITE); lv_anim_start(&q); } }
    dot(a, 160, 134, has ? 190 : 120, has ? 0xFFCE66 : CORAL); mark(a, 160, 134, has ? IC_CHECK : IC_BROADCAST, &ic56, INK);
    snprintf(s, sizeof s, has ? "%s is ready" : "Press \"%s\"", rm_act(p, M.act)); say_ = txt(a, s, fit(F_SUB, true), INK); one_line(say_, 296, fit(F_SUB, true)); lv_obj_set_style_text_align(say_, LV_TEXT_ALIGN_CENTER, 0); lv_obj_set_pos(say_, 12, 258);
    say2_ = txt(a, has ? "Try it on your device, or teach it again." : "Point your remote at the receiver, close by, and press that button once.", fit(F_CAP, false), INK); lv_obj_set_width(say2_, 280); lv_obj_set_style_text_align(say2_, LV_TEXT_ALIGN_CENTER, 0); lv_obj_set_pos(say2_, 20, 294);
    int x = 332, w = MW - x; lv_obj_t *r = box(f, x, 0, w, MH - 68); lv_obj_add_flag(r, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scroll_dir(r, LV_DIR_VER); lv_obj_set_scrollbar_mode(r, LV_SCROLLBAR_MODE_OFF);
    int h = n <= 5 ? 54 : 50; lv_obj_t *cur = NULL;
    for (int i = 0; i < n; i++) {
        lv_obj_t *o = box(r, 0, i * (h + 6), w, h); bool on = i == M.act; bg(o, on ? AMB : T.row, h / 2 > 24 ? 24 : h / 2); lv_obj_set_style_bg_color(o, COL(on ? 0xE89E00 : T.row_press), LV_STATE_PRESSED); tap(o, act_cb, (void *)(intptr_t)i); if (on) cur = o; if (page_entering) enter_up(o, i);
        lab(o, 20, (h - lv_font_get_line_height(fit(F_BODY, true))) / 2, 0, rm_act(p, i), fit(F_BODY, true), on ? INK : T.text); int k = p->code[i]; l = txt(o, k && k <= nk ? ir_name(K + k - 1) : "Not taught yet", fit(F_CAP, false), on ? INK : T.text2); lv_obj_align(l, LV_ALIGN_RIGHT_MID, k ? -50 : -20, 0); if (k) { l = txt(o, IC_CHECK_CIRCLE, &ic24, on ? INK : GREEN); lv_obj_align(l, LV_ALIGN_RIGHT_MID, -16, 0); }
    }
    if (cur) { lv_obj_update_layout(r); lv_obj_scroll_to_view(cur, LV_ANIM_OFF); }
    if (has) { big(f, x, MH - 56, 130, "Test", AMB, INK, test_cb, NULL); big(f, x + 140, MH - 56, 130, "Again", T.row, T.text, again_cb, NULL); big(f, x + 280, MH - 56, w - 280, "Done", T.row, T.text, done_cb, NULL); }
    else { big(f, x, MH - 56, (w - 10) / 2, "Show the wiring", T.row, T.text, wire_cb, NULL); big(f, x + (w + 10) / 2, MH - 56, (w - 10) / 2, "Later", T.row, T.text, done_cb, NULL); ear(true); }
}
static void teach_tick(void)
{
    if (got_at && lv_tick_elaps(got_at) > 1100) {              // on to the next one that is still empty
        got_at = 0; rm_part_t *p = C.p + M.sel; for (int i = 0; i < rm_acts(p->type); i++) if (!p->code[i]) { M.act = i; redo(); return; }
        return;
    }
    if (C.p[M.sel].code[M.act]) return;
    ir_t c; int r = plat_ir_heard(&c); if (!r) return;
    if (r < 0) { set_text(say2_, ++bad_n > 2 ? "Still not clear. Check the wiring, and keep other light away from the receiver." : "That wasn't clear. Hold the remote closer and press once more."); return; }
    if (nk >= RM_CODES) rm_tidy(&C, K, &nk);
    if (nk >= RM_CODES) { plat_ir_listen(false); toast(IC_INFO, T.accent, "This controller can't learn more signals"); return; }
    K[nk++] = c; C.p[M.sel].code[M.act] = nk; plat_ir_listen(false); rm_save_codes(slot_, K, nk); save(); chime_ring(2); got_at = lv_tick_get() | 1; bad_n = 0; redo();
}
/* ---- which wire goes where ---- */
static void v_wire(lv_obj_t *f)
{
    static const struct { const char *t, *s, *icon; uint32_t c, r[3]; const char *w[3][2]; } B[2] = {
        { "Receiver", "Hears your old remote", IC_EYE, CRM, { 0xE2432F, 0x2B2620, 0xF2B705 }, { { "VCC, or +", "3V3" }, { "GND, or -", "GND" }, { "OUT, or S", "GPIO 30" } } },
        { "Sender", "Talks to your device", IC_BROADCAST, TAU, { 0xE2432F, 0x2B2620, 0xF08A1D }, { { "VCC, or +", "3V3" }, { "GND, or -", "GND" }, { "DAT, or S", "GPIO 29" } } } };
    for (int k = 0; k < 2; k++) {
        lv_obj_t *o = box(f, k * 378, 0, 366, MH - 68); bg(o, B[k].c, 30); if (page_entering) enter_up(o, k); dot(o, 52, 50, 64, k ? AMB : BLU); mark(o, 52, 50, B[k].icon, &ic32, INK); lab(o, 98, 20, 250, B[k].t, fit(F_SUB, true), INK); lab(o, 98, 50, 250, B[k].s, &fs_15, INK);
        for (int i = 0; i < 3; i++) { lv_obj_t *r = box(o, 16, 98 + i * 64, 334, 56); bg(r, 0xFFFFFF, 20); lv_obj_t *d = box(r, 16, 22, 40, 12); bg(d, B[k].r[i], 6); lab(r, 72, 17, 0, B[k].w[i][0], &fs_15, INK); lv_obj_t *c = box(r, 0, 0, LV_SIZE_CONTENT, 34); lv_obj_set_align(c, LV_ALIGN_RIGHT_MID); lv_obj_set_x(c, -12); bg(c, INK, 17); lv_obj_set_style_pad_hor(c, 14, 0); lv_obj_t *l = txt(c, B[k].w[i][1], &fs_15, 0xFFFFFF); lv_obj_set_align(l, LV_ALIGN_LEFT_MID); }
    }
    lab(f, 6, MH - 52, 470, "Switch the board off before you plug wires in. Use 3V3, not 5V. A sender that is only an LED needs a resistor.", fit(F_CAP, false), T.text2); big(f, 500, MH - 56, MW - 500, "Done", AMB, INK, teach_cb, NULL);
}
/* ---- names ---- */
static lv_obj_t *field;
static void named(lv_event_t *e)
{
    (void)e; if (!field) return;
    char n[32]; lv_strlcpy(n, lv_textarea_get_text(field), sizeof n); char *s = n; while (*s == ' ') s++; if (!*s) { toast(IC_INFO, T.accent, "Type a name first"); return; }
    if (M.naming) lv_strlcpy(C.name, s, sizeof C.name); else if (M.sel >= 0) { lv_strlcpy(C.p[M.sel].name, s, sizeof C.p[0].name); C.p[M.sel].icon = 0; }
    save(); view(V_EDIT);
}
static void f_focus(lv_event_t *e) { kbd_open(lv_event_get_target_obj(e), "Save", named); }
static void f_gone(lv_event_t *e) { (void)e; field = NULL; }
static const struct { const char *n; uint8_t i; } PRE[] = { { "Power", 1 }, { "Source", 2 }, { "Volume +", 3 }, { "Volume -", 4 }, { "Mute", 5 }, { "Home", 6 }, { "Back", 7 }, { "Menu", 8 }, { "Channel +", 9 }, { "Channel -", 10 }, { "Play", 14 }, { "Pause", 15 }, { "Fan", 16 }, { "Light", 17 }, { "Horn", 13 }, { "Stop", 18 } };
static void pre_cb(lv_event_t *e) { int i = (intptr_t)lv_event_get_user_data(e); if (M.sel >= 0) { lv_strlcpy(C.p[M.sel].name, PRE[i].n, sizeof C.p[0].name); C.p[M.sel].icon = PRE[i].i; save(); } view(V_EDIT); }
static void v_name(lv_obj_t *f)
{
    field = kbd_field(f, M.naming ? "Name of this controller" : "Your own name", false, M.naming ? 22 : 13); lv_obj_set_pos(field, 0, 0); lv_obj_set_width(field, 590); lv_obj_add_event_cb(field, f_focus, LV_EVENT_CLICKED, NULL); lv_obj_add_event_cb(field, f_gone, LV_EVENT_DELETE, NULL);
    big(f, 602, 0, MW - 602, "Save", AMB, INK, named, NULL); const char *old = M.naming ? C.name : M.sel >= 0 ? C.p[M.sel].name : "";
    if (M.naming || M.sel < 0 || C.p[M.sel].type != W_BTN) { lv_textarea_set_text(field, old); kbd_open(field, "Save", named); return; }
    if (!C.p[M.sel].icon && strcmp(old, "Button")) lv_textarea_set_text(field, old);
    for (int i = 0; i < 16; i++) { static const uint32_t CC[] = { CRM, AMB, TAU, BLU, CORAL }; uint32_t c = CC[(i + i / 4) % 5]; lv_obj_t *o = box(f, i % 4 * 189, 70 + i / 4 * 75, 177, 67); bg(o, c, 22); press_col(o, c); lv_obj_t *l = txt(o, PI[PRE[i].i], &ic32, INK); lv_obj_align(l, LV_ALIGN_LEFT_MID, 16, 0); l = txt(o, PRE[i].n, &fs_15, INK); lv_obj_align(l, LV_ALIGN_LEFT_MID, 60, 0); tap(o, pre_cb, (void *)(intptr_t)i); if (page_entering) enter_up(o, i / 4); }
}
static void b_make(lv_obj_t *b) { lv_obj_t *f = frame(b); switch (M.v) { case V_LINK: v_link(f); break; case V_KIND: v_kind(f); break; case V_EDIT: v_edit(f); break; case V_TEACH: v_teach(f); break; case V_NAME: v_name(f); break; default: v_wire(f); } }
static void t_make(void) { if (M.v == V_TEACH && M.sel >= 0 && M.sel < C.n) teach_tick(); }
static void c_make(void) { if (M.v == V_TEACH && slot_ >= 0) { rm_tidy(&C, K, &nk); rm_save_codes(slot_, K, nk); save(); } if (open_ir) { plat_ir_close(); open_ir = false; } rm_flush(); }
static bool u_make(void)
{
    if (dialog_any()) return false;
    if (M.v == V_LINK || M.v == V_EDIT) return false;
    view(M.v == V_KIND ? V_LINK : M.v == V_WIRE ? V_TEACH : V_EDIT); return true;
}
static const char *n_make(void) { return M.v == V_LINK ? "How does it talk?" : M.v == V_KIND ? "Pick a start" : M.v == V_EDIT ? C.name : M.v == V_TEACH ? "Teach it" : M.v == V_WIRE ? "Connect the infrared parts" : M.naming ? "Name the controller" : "What does it do?"; }
static const char *b_make_name(void) { return M.v == V_KIND ? "Connection" : M.v == V_TEACH || M.v == V_NAME ? "Designer" : M.v == V_WIRE ? "Teach" : NULL; }

/* ================================================================= using it */
static struct { look_t k[RM_PARTS]; bool sw[RM_PARTS]; int act[RM_PARTS]; float vx[RM_PARTS], vy[RM_PARTS]; struct { int id, part; } f[5]; int irp; lv_timer_t *t; lv_obj_t *f_; uint32_t warned; } P;      // act: which action is down; irp: the part that is sending now
#define PW (MW / GW)
#define PH (MH / GH)
static void no_signal(const char *n) { if (P.warned && lv_tick_elaps(P.warned) < 2500) return; P.warned = lv_tick_get() | 1; char b[80]; snprintf(b, sizeof b, "\"%s\" has no signal yet. Tap Edit to teach it.", n); toast(IC_INFO, T.accent, b); }
static void send(int i, int a, bool hold)
{
    if (C.link != L_IR) return;
    int k = C.p[i].code[a]; if (!k || k > nk) { no_signal(rm_act(C.p + i, a)); return; }
    plat_ir_press(K + k - 1); if (hold) P.irp = i; else plat_ir_release();
}
static void stop(int i) { if (P.irp == i) { plat_ir_release(); P.irp = -1; } }
static void glow(lv_obj_t *o, uint32_t c, bool on) { lv_obj_set_style_bg_color(o, on ? lv_color_mix(lv_color_white(), COL(c), 120) : COL(c), 0); }
static void pad_show(int i, int a)
{
    look_t *k = P.k + i; int m = LV_MIN(k->w, k->h) - 10, r = m / 2 - m / 8, d = m / 3, cx = k->w / 2, cy = k->h / 2; lv_obj_set_style_opa(k->a, a >= 0 && a < 4 ? 60 : 0, 0); lv_obj_set_style_bg_color(k->b, COL(a == 4 ? 0x5A5140 : INK), 0);
    if (a >= 0 && a < 4) lv_obj_set_pos(k->a, cx + (a == 2 ? -r : a == 3 ? r : 0) - d / 2, cy + (a == 0 ? -r : a == 1 ? r : 0) - d / 2);
}
static int zone(int i, int x, int y)          // what is under the finger inside a part
{
    look_t *k = P.k + i; const rm_part_t *p = C.p + i;
    if (p->type == W_PAD) { int m = LV_MIN(k->w, k->h) - 10, dx = x - k->w / 2, dy = y - k->h / 2; if (dx * dx + dy * dy < m * m * 36 / 1000) return 4; return abs(dx) > abs(dy) ? (dx < 0 ? 2 : 3) : (dy < 0 ? 0 : 1); }
    if (p->type == W_NUM) { int c = LV_CLAMP(0, x * 3 / k->w, 2), r = LV_CLAMP(0, y * 4 / k->h, 3); return r < 3 ? r * 3 + c : c == 1 ? 9 : -1; }
    return 0;
}
static void stick_show(int i) { look_t *k = P.k + i; int m = LV_MIN(k->w, k->h) - 10, d = m * 46 / 100, r = (m - d) / 2; lv_obj_set_pos(k->b, k->w / 2 + (int)(P.vx[i] * r) - d / 2, k->h / 2 + (int)(P.vy[i] * r) - d / 2); }
static void slide_show(int i) { look_t *k = P.k + i; bool v = k->h > k->w; int len = (v ? k->h : k->w) - 16, d = 48, at = (int)(P.vx[i] * len); if (v) { lv_obj_set_pos(k->a, k->w / 2 - 9, 8 + len - at); lv_obj_set_size(k->a, 18, at); lv_obj_set_pos(k->b, (k->w - d) / 2, LV_CLAMP(0, 8 + len - at - d / 2, k->h - d)); } else { lv_obj_set_size(k->a, at, 18); lv_obj_set_pos(k->b, LV_CLAMP(0, 8 + at - d / 2, k->w - d), (k->h - d) / 2); } }
static void at_part(int i, int x, int y, bool fresh)
{
    const rm_part_t *p = C.p + i; look_t *k = P.k + i;
    if (p->type == W_PAD || p->type == W_NUM) {
        int a = zone(i, x, y); if (a == P.act[i]) return;
        if (!fresh && (a == 4 || p->type == W_NUM)) return;              // sliding a thumb changes the direction, nothing else
        if (p->type == W_NUM && P.act[i] >= 0) glow(lv_obj_get_child(k->a, P.act[i]), PAL[p->col], false);
        stop(i); P.act[i] = a; if (a < 0) return;
        if (p->type == W_PAD) pad_show(i, a); else glow(lv_obj_get_child(k->a, a), PAL[p->col], true);
        send(i, a, true);
    } else if (p->type == W_BTN) { if (fresh) { P.act[i] = 0; glow(k->a, PAL[p->col], true); send(i, 0, true); } }
    else if (p->type == W_SWITCH) { if (fresh) { P.sw[i] = !P.sw[i]; int th = lv_obj_get_height(k->a), tw = lv_obj_get_width(k->a); anim(k->b, a_x, lv_obj_get_x(k->b), P.sw[i] ? tw - th + 5 : 5, 160, 0, NULL); bg(k->a, P.sw[i] ? PAL[p->col] : T.night ? 0x323A50 : 0xCBD3E0, th / 2); send(i, P.sw[i] ? 0 : 1, false); } }
    else if (p->type == W_STICK) { int m = LV_MIN(k->w, k->h) - 10; float r = (m - m * .46f) / 2, vx = (x - k->w / 2) / r, vy = (y - k->h / 2) / r, l = sqrtf(vx * vx + vy * vy); if (l > 1) { vx /= l; vy /= l; } P.vx[i] = vx; P.vy[i] = vy; stick_show(i); }
    else if (p->type == W_SLIDE) { bool v = k->h > k->w; int len = (v ? k->h : k->w) - 16; float t = v ? 1 - (y - 8) / (float)len : (x - 8) / (float)len; P.vx[i] = t < 0 ? 0 : t > 1 ? 1 : t; slide_show(i); }
}
static void leave_part(int i)
{
    const rm_part_t *p = C.p + i; look_t *k = P.k + i; stop(i);
    if (p->type == W_PAD) pad_show(i, -1); else if (p->type == W_NUM && P.act[i] >= 0) glow(lv_obj_get_child(k->a, P.act[i]), PAL[p->col], false); else if (p->type == W_BTN) glow(k->a, PAL[p->col], false); else if (p->type == W_STICK) { P.vx[i] = P.vy[i] = 0; stick_show(i); }        // a stick jumps back to the middle: whatever it drives stops
    P.act[i] = -1;
}
static void let_go(void) { for (int j = 0; j < 5; j++) if (P.f[j].id >= 0) { if (P.f[j].part >= 0) leave_part(P.f[j].part); P.f[j].id = -1; } plat_ir_release(); P.irp = -1; }
static void play_step(lv_timer_t *t)
{
    (void)t; if (!P.f_) return;
    if (!page_top(&PG_REMOTE_PLAY) || dialog_any() || panel_open() || ui_asleep()) { let_go(); return; }
    finger_t g[5]; int n = plat_fingers_get(g, 5); lv_area_t a; lv_obj_get_coords(P.f_, &a); if (n) lv_display_trigger_activity(NULL);
    for (int j = 0; j < 5; j++) if (P.f[j].id >= 0) { bool still = false; for (int q = 0; q < n; q++) still |= g[q].id == P.f[j].id; if (!still) { if (P.f[j].part >= 0) leave_part(P.f[j].part); P.f[j].id = -1; } }
    for (int q = 0; q < n; q++) {
        int j = 0; while (j < 5 && P.f[j].id != g[q].id) j++;
        int x = g[q].x - a.x1, y = g[q].y - a.y1;
        if (j < 5) { int i = P.f[j].part; if (i >= 0) at_part(i, x - C.p[i].x * PW, y - C.p[i].y * PH, false); continue; }
        for (j = 0; j < 5 && P.f[j].id >= 0; j++) {}
        if (j == 5) continue;
        P.f[j].id = g[q].id; P.f[j].part = -1;
        for (int i = 0; i < C.n; i++) { int px = x - C.p[i].x * PW, py = y - C.p[i].y * PH; bool busy = false; for (int z = 0; z < 5; z++) busy |= z != j && P.f[z].id >= 0 && P.f[z].part == i; if (!busy && C.p[i].type != W_VALUE && px >= 0 && py >= 0 && px < P.k[i].w && py < P.k[i].h) { P.f[j].part = i; at_part(i, px, py, true); break; } }
    }
}
static void edit_cb(lv_event_t *e) { (void)e; M.sel = -1; M.v = V_EDIT; M.fresh = false; M.from_play = true; page_open(&PG_REMOTE_MAKE); }
static void p_gone(lv_event_t *e) { (void)e; plat_ir_release(); if (P.t) lv_timer_delete(P.t); P.t = NULL; P.f_ = NULL; plat_fingers(false); }
static void b_play(lv_obj_t *b)
{
    lv_obj_t *f = frame(b); memset(&P, 0, sizeof P); P.irp = -1; for (int i = 0; i < 5; i++) P.f[i].id = -1;
    if (slot_ < 0) return;                               // it was deleted in the designer: t_play goes back
    if (!made_from_edit) corner(b, IC_PENCIL_SIMPLE, "Edit", edit_cb);
    P.f_ = f; lv_obj_add_flag(f, LV_OBJ_FLAG_CLICKABLE); lv_obj_remove_flag(f, LV_OBJ_FLAG_GESTURE_BUBBLE); lv_obj_add_event_cb(f, p_gone, LV_EVENT_DELETE, NULL);
    for (int i = 0; i < C.n; i++) { P.k[i] = part(f, C.p + i, PW, PH, true); P.act[i] = -1; if (C.p[i].type == W_SLIDE) { P.vx[i] = .5f; slide_show(i); } }
    if (!C.n) { lv_obj_t *l = txt(f, "Nothing here yet. Tap Edit to add parts.", fit(F_SUB, true), T.text2); lv_obj_center(l); }
    if (C.link == L_IR && !open_ir) { open_ir = plat_ir_open(); if (!open_ir) toast(IC_WARNING_CIRCLE, T.danger, plat_ir_problem() ? plat_ir_problem() : "Infrared couldn't be started"); }
    if (open_ir) plat_ir_listen(false);
    plat_fingers(true); P.t = lv_timer_create(play_step, 10, NULL);
}
static bool told; static void t_play(void) { if (slot_ < 0) { page_back(); return; } if (!told && C.link != L_IR && slot_ >= 0) { told = true; char s[80]; snprintf(s, sizeof s, "Practice only. Sending over %s comes in a later version.", LK[C.link].name); toast(IC_INFO, T.accent, s); } }
static void c_play(void) { told = false; made_from_edit = false; if (open_ir) { plat_ir_close(); open_ir = false; } }
static const char *n_play(void) { return slot_ < 0 ? "Remote" : C.name; }

/* ================================================================ my controllers */
static void ctl_cb(lv_event_t *e) { if (!pick((intptr_t)lv_event_get_user_data(e))) { toast(IC_WARNING_CIRCLE, T.danger, "It couldn't be opened"); return; } made_from_edit = false; page_open(&PG_REMOTE_PLAY); }
static void new_cb(lv_event_t *e) { (void)e; slot_ = -1; memset(&C, 0, sizeof C); M.v = V_LINK; M.sel = -1; M.fresh = false; M.from_play = false; page_open(&PG_REMOTE_MAKE); }
static void b_remote(lv_obj_t *b)
{
    lv_obj_t *f = frame(b); load_all(); int n = 0; if (!all) return;
    for (int i = 0; i < RM_MAX; i++) if (have[i]) {
        const rm_t *c = all + i; uint32_t k = LK[c->link].c; lv_obj_t *o = box(f, n % 4 * 189, n / 4 * 187, 177, 178); bg(o, k, 26); press_col(o, k); dot(o, 88, 72, 104, c->link == 3 ? 0xD9D1CB : c->link == 2 ? 0x55B4E2 : c->link == 1 ? 0xF58A7B : 0xFFCE66); mark(o, 88, 72, CI[c->icon < 5 ? c->icon : 0], &ic56, INK);
        const lv_font_t *ft = fit(F_BODY, true); lv_obj_t *l = txt(o, c->name, ft, INK); one_line(l, 148, ft); lv_obj_set_pos(l, 16, 178 - 14 - lv_font_get_line_height(ft)); tag(o, LK[c->link].name); tap(o, ctl_cb, (void *)(intptr_t)i); if (page_entering) enter_up(o, n / 2); n++;
    }
    if (n) {
        if (n < RM_MAX) { lv_obj_t *o = box(f, n % 4 * 189, n / 4 * 187, 177, 178); bg(o, T.row, 26); lv_obj_set_style_bg_color(o, COL(T.row_press), LV_STATE_PRESSED); dot(o, 88, 72, 104, T.night ? 0x2C3449 : 0xD6DEE9); mark(o, 88, 72, IC_PLUS, &ic32, T.text); const lv_font_t *ft = fit(F_BODY, true); lab(o, 16, 178 - 14 - lv_font_get_line_height(ft), 0, "New", ft, T.text); tap(o, new_cb, NULL); if (page_entering) enter_up(o, n / 2); }
        return;
    }
    lv_obj_t *a = box(f, 0, 0, MW, MH); bg(a, AMB, 30); dot(a, 566, 183, 320, 0xFFCE66); dot(a, 470, 318, 84, BLU); dot(a, 676, 56, 56, CORAL); mark(a, 566, 183, IC_JOYSTICK, &ic56, INK);
    lv_obj_t *q = box(a, 416, 98, 300, 170); bg(q, INK, 60); dot(q, 82, 85, 104, CRM); mark(q, 82, 48, IC_CARET_UP, &ic24, INK); mark(q, 82, 122, IC_CARET_DOWN, &ic24, INK); mark(q, 45, 85, IC_CARET_LEFT, &ic24, INK); mark(q, 119, 85, IC_CARET_RIGHT, &ic24, INK); dot(q, 226, 85, 96, 0x3A3428); dot(q, 232, 79, 58, BLU); dot(q, 154, 40, 24, CORAL);
    lv_obj_t *l = lab(a, 30, 48, 0, "Make a remote", fnt(F_BIG, true), INK); lab(a, 32, 110, 350, "Drag buttons onto the screen, teach them what to send, and use it.", fit(F_SUB, false), INK); if (page_entering) enter_up(l, 0);
    big(a, 30, MH - 86, 220, "New controller", INK, 0xFFFFFF, new_cb, NULL);
}
static void c_remote(void) { rm_flush(); free(all); all = NULL; free(K); K = NULL; nk = 0; slot_ = -1; }
void remote_home(char *b, size_t n) { snprintf(b, n, "Design your own controller for the things around you."); }
const page_t PG_REMOTE = { .title = "Remote", .build = b_remote, .closed = c_remote },
    PG_REMOTE_MAKE = { .title = "Designer", .build = b_make, .tick = t_make, .closed = c_make, .up = u_make, .name = n_make, .up_name = b_make_name },
    PG_REMOTE_PLAY = { .title = "Controller", .build = b_play, .tick = t_play, .closed = c_play, .name = n_play };
