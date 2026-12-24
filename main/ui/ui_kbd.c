// On-screen keyboard and the text fields that open it.
#include "ui.h"
#include "lvgl_private.h"
#include <string.h>
#define KH 252
static lv_obj_t *wrap, *mx, *pop, *pop_l, *target;
static lv_event_cb_t enter_cb;
static bool unshift;                      // drop a one-shot shift when the finger lifts
static int layer, shift;                  // layer 0 letters, 1 numbers, 2 more symbols; shift 1 once, 2 locked
static uint32_t shift_t;
static char enter_txt[16] = "Done";

#define NUM "1", "2", "3", "4", "5", "6", "7", "8", "9", "0"
static const char *LOW[] = { NUM, "\n", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "\n", " ", "a", "s", "d", "f", "g", "h", "j", "k", "l", " ", "\n",
    IC_ARROW_FAT_UP, "z", "x", "c", "v", "b", "n", "m", IC_BACKSPACE, "\n", "#+=", IC_KEYBOARD IC_CARET_DOWN, ",", "space", ".", IC_CARET_LEFT, IC_CARET_RIGHT, enter_txt, "" };
static const char *UPP[] = { NUM, "\n", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "\n", " ", "A", "S", "D", "F", "G", "H", "J", "K", "L", " ", "\n",
    IC_ARROW_FAT_UP, "Z", "X", "C", "V", "B", "N", "M", IC_BACKSPACE, "\n", "#+=", IC_KEYBOARD IC_CARET_DOWN, ",", "space", ".", IC_CARET_LEFT, IC_CARET_RIGHT, enter_txt, "" };
static const char *SYM[] = { "!", "@", "#", "$", "%", "^", "&", "*", "(", ")", "\n", "-", "_", "=", "+", "[", "]", "{", "}", "\\", "|", "\n", " ", ";", ":", "'", "\"", "/", "?", "<", ">", "~", " ", "\n",
    "\xC2\xA3", "`", "\xC2\xB0", "\xC2\xA5", "\xC2\xA7", "\xC2\xA9", "\xC2\xAE", "\xC2\xB1", IC_BACKSPACE, "\n", "ABC", IC_KEYBOARD IC_CARET_DOWN, ",", "space", ".", IC_CARET_LEFT, IC_CARET_RIGHT, enter_txt, "" };
#define K LV_BUTTONMATRIX_CTRL_NO_REPEAT
#define KW(w) (lv_buttonmatrix_ctrl_t)(K | (w))
#define FN(w) (lv_buttonmatrix_ctrl_t)(K | LV_BUTTONMATRIX_CTRL_CUSTOM_1 | LV_BUTTONMATRIX_CTRL_CLICK_TRIG | (w))
#define RP(w) (lv_buttonmatrix_ctrl_t)(LV_BUTTONMATRIX_CTRL_CUSTOM_1 | (w))
#define HI(w) (lv_buttonmatrix_ctrl_t)(K | LV_BUTTONMATRIX_CTRL_HIDDEN | (w))
#define TEN KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), KW(4)
static const lv_buttonmatrix_ctrl_t CT[] = { TEN, TEN, HI(1), KW(2), KW(2), KW(2), KW(2), KW(2), KW(2), KW(2), KW(2), KW(2), HI(1),
    FN(6), KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), RP(6), FN(5), FN(5), KW(4), KW(14), KW(4), RP(4), RP(4), FN(8) };
static const lv_buttonmatrix_ctrl_t CS[] = { TEN, TEN, HI(1), KW(2), KW(2), KW(2), KW(2), KW(2), KW(2), KW(2), KW(2), KW(2), HI(1),
    KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), KW(4), RP(6), FN(5), FN(5), KW(4), KW(14), KW(4), RP(4), RP(4), FN(8) };

static void apply(void)
{
    if (layer) { lv_buttonmatrix_set_map(mx, SYM); lv_buttonmatrix_set_ctrl_map(mx, CS); }
    else { lv_buttonmatrix_set_map(mx, shift ? UPP : LOW); lv_buttonmatrix_set_ctrl_map(mx, CT); }
}
static void look(lv_event_t *e)          // colour the special keys
{
    lv_draw_task_t *t = lv_event_get_draw_task(e);
    lv_draw_dsc_base_t *b = lv_draw_task_get_draw_dsc(t);
    if (b->part != LV_PART_ITEMS) return;
    uint32_t id = b->id1;
    const char *s = lv_buttonmatrix_get_button_text(mx, id);
    if (!s) return;
    bool pressed = lv_buttonmatrix_get_selected_button(mx) == id && lv_obj_has_state(mx, LV_STATE_PRESSED);
    bool ent = s == enter_txt, sh = !strcmp(s, IC_ARROW_FAT_UP), fn = lv_buttonmatrix_has_button_ctrl(mx, id, LV_BUTTONMATRIX_CTRL_CUSTOM_1);
    lv_draw_fill_dsc_t *f = lv_draw_task_get_fill_dsc(t);
    if (f) f->color = COL(pressed ? T.key_press : ent ? T.accent : sh && shift ? (shift == 2 ? T.accent : T.text) : fn ? T.key2 : T.key);
    lv_draw_label_dsc_t *l = lv_draw_task_get_label_dsc(t);
    if (l) {
        l->color = COL(ent ? T.on_accent : sh && shift ? (shift == 2 ? T.on_accent : T.bg) : T.text);
        if (!strcmp(s, "space")) { l->color = COL(T.text2); }
    }
}
static void bubble(bool on)
{
    uint32_t id = lv_buttonmatrix_get_selected_button(mx);
    const char *s = on ? lv_buttonmatrix_get_button_text(mx, id) : NULL;
    if (!s || lv_buttonmatrix_has_button_ctrl(mx, id, LV_BUTTONMATRIX_CTRL_CUSTOM_1) || !strcmp(s, "space")) { lv_obj_add_flag(pop, LV_OBJ_FLAG_HIDDEN); return; }
    lv_area_t a = ((lv_buttonmatrix_t *)mx)->button_areas[id], m;
    lv_obj_get_coords(mx, &m);
    lv_label_set_text(pop_l, s);
    lv_obj_set_pos(pop, LV_CLAMP(4, m.x1 + (a.x1 + a.x2) / 2 - 32, SW - 68), m.y1 + a.y1 - 70);
    lv_obj_remove_flag(pop, LV_OBJ_FLAG_HIDDEN);
}
static void key(lv_event_t *e)
{
    lv_event_code_t c = lv_event_get_code(e);
    if (c == LV_EVENT_PRESSED || c == LV_EVENT_PRESSING) { static uint32_t last; uint32_t id = lv_buttonmatrix_get_selected_button(mx); if (c == LV_EVENT_PRESSED || id != last) { last = id; bubble(id != LV_BUTTONMATRIX_BUTTON_NONE); } return; }
    if (c == LV_EVENT_RELEASED || c == LV_EVENT_PRESS_LOST) { bubble(false); if (unshift) { unshift = false; shift = 0; apply(); } return; }
    const char *s = lv_buttonmatrix_get_button_text(mx, lv_buttonmatrix_get_selected_button(mx));
    if (!s || !target) return;
    if (!strcmp(s, IC_ARROW_FAT_UP)) {
        bool dbl = lv_tick_elaps(shift_t) < 380; shift_t = lv_tick_get();
        shift = dbl && shift ? 2 : shift ? 0 : 1; apply(); return;
    }
    if (!strcmp(s, "#+=")) { layer = 1; apply(); return; }
    if (!strcmp(s, "ABC")) { layer = 0; apply(); return; }
    if (s == enter_txt) { if (enter_cb) { lv_event_cb_t f = enter_cb; f(e); } else kbd_close(); return; }
    if (!strcmp(s, IC_KEYBOARD IC_CARET_DOWN)) { kbd_close(); return; }
    if (!strcmp(s, IC_BACKSPACE)) { lv_textarea_delete_char(target); return; }
    if (!strcmp(s, IC_CARET_LEFT)) { lv_textarea_cursor_left(target); return; }
    if (!strcmp(s, IC_CARET_RIGHT)) { lv_textarea_cursor_right(target); return; }
    lv_textarea_add_text(target, !strcmp(s, "space") ? " " : s);
    if (shift == 1 && !layer) unshift = true;
}
static void build(void)
{
    wrap = box(lv_layer_top(), 0, SH, SW, KH);
    lv_obj_add_flag(wrap, LV_OBJ_FLAG_CLICKABLE);
    mx = lv_buttonmatrix_create(wrap);
    lv_obj_remove_style_all(mx);
    lv_obj_set_size(mx, SW, KH);
    lv_obj_set_style_pad_all(mx, 7, 0); lv_obj_set_style_pad_gap(mx, 6, 0);
    lv_obj_set_style_radius(mx, 9, LV_PART_ITEMS);
    lv_obj_set_style_bg_opa(mx, 255, LV_PART_ITEMS);
    lv_obj_add_flag(mx, LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS);
    lv_obj_remove_flag(mx, LV_OBJ_FLAG_CLICK_FOCUSABLE);
    lv_obj_add_event_cb(mx, look, LV_EVENT_DRAW_TASK_ADDED, NULL);
    lv_event_code_t ev[] = { LV_EVENT_VALUE_CHANGED, LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST };
    for (int i = 0; i < 5; i++) lv_obj_add_event_cb(mx, key, ev[i], NULL);
    pop = box(lv_layer_sys(), 0, 0, 64, 66);
    lv_obj_set_style_border_width(pop, 1, 0);
    pop_l = txt(pop, "", fnt(F_HEAD, true), 0); lv_obj_center(pop_l);
    lv_obj_add_flag(pop, LV_OBJ_FLAG_HIDDEN);
}
static void tucked(lv_anim_t *a) { (void)a; if (!target) lv_obj_add_flag(wrap, LV_OBJ_FLAG_HIDDEN); }       // only ever visible while a field is being edited
bool kbd_is_open(void) { return target != NULL; }
void kbd_open(lv_obj_t *ta, const char *enter, lv_event_cb_t cb)
{
    if (!wrap) build();
    if (target && target != ta) lv_obj_remove_state(target, LV_STATE_FOCUSED);
    bool was = target != NULL;
    target = ta; enter_cb = cb;
    lv_strlcpy(enter_txt, enter ? enter : "Done", sizeof enter_txt);
    lv_obj_add_state(ta, LV_STATE_FOCUSED);
    bg(wrap, T.night ? 0x10141F : 0xD5DBE6, 0);
    lv_obj_set_style_text_font(mx, fnt(LV_MIN(F_SUB, F_SUB + 2 - cfg.text_size), false), LV_PART_ITEMS);
    bg(pop, T.night ? 0x4A5672 : 0xFFFFFF, 14); lv_obj_set_style_border_color(pop, COL(T.line), 0); lv_obj_set_style_text_color(pop_l, COL(T.text), 0);
    layer = 0; shift = 0; apply();
    lv_obj_remove_flag(wrap, LV_OBJ_FLAG_HIDDEN);
    if (!was) { lv_anim_delete(wrap, a_y); anim(wrap, a_y, lv_obj_get_style_y(wrap, 0), SH - KH, 380, 0, NULL); }
    lv_obj_move_foreground(wrap);
}
void kbd_close(void)
{
    if (!target) return;
    lv_obj_remove_state(target, LV_STATE_FOCUSED);
    target = NULL; enter_cb = NULL;
    bubble(false);
    lv_anim_delete(wrap, a_y);
    anim(wrap, a_y, lv_obj_get_style_y(wrap, 0), SH, 280, 0, tucked);
}
static void ta_gone(lv_event_t *e) { if (target == lv_event_get_target_obj(e)) { target = NULL; enter_cb = NULL; if (wrap) { lv_anim_delete(wrap, a_y); anim(wrap, a_y, lv_obj_get_style_y(wrap, 0), SH, 280, 0, tucked); lv_obj_add_flag(pop, LV_OBJ_FLAG_HIDDEN); } } }
static void eye(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_user_data(e), *l = lv_obj_get_child(lv_event_get_current_target_obj(e), 0);
    bool hide = !lv_textarea_get_password_mode(ta);
    lv_textarea_set_password_mode(ta, hide);
    lv_label_set_text(l, hide ? IC_EYE : IC_EYE_SLASH);
}
lv_obj_t *kbd_field(lv_obj_t *p, const char *hint, bool secret, int max)
{
    lv_obj_t *ta = lv_textarea_create(p);
    lv_obj_remove_style_all(ta);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_max_length(ta, max);
    lv_textarea_set_placeholder_text(ta, hint);
    lv_textarea_set_password_bullet(ta, "\xE2\x80\xA2");
    lv_textarea_set_password_show_time(ta, 900);
    lv_obj_set_height(ta, 54);
    bg(ta, T.field, 14);
    const lv_font_t *f = fnt(F_BODY, false);
    lv_obj_set_style_text_font(ta, f, 0);
    lv_obj_set_style_text_color(ta, COL(T.text), 0);
    lv_obj_set_style_text_color(ta, COL(T.text2), LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_set_style_pad_hor(ta, 16, 0); lv_obj_set_style_pad_ver(ta, (54 - lv_font_get_line_height(f)) / 2, 0);
    lv_obj_set_style_border_width(ta, 2, 0); lv_obj_set_style_border_color(ta, COL(T.line), 0);
    lv_obj_set_style_border_color(ta, COL(T.accent), LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(ta, 2, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_side(ta, LV_BORDER_SIDE_LEFT, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(ta, COL(T.accent), LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_set_style_anim_duration(ta, 450, LV_PART_CURSOR | LV_STATE_FOCUSED);
    lv_obj_add_event_cb(ta, ta_gone, LV_EVENT_DELETE, NULL);
    if (secret) {
        lv_textarea_set_password_mode(ta, true);
        lv_obj_set_style_pad_right(ta, 58, 0);
        lv_obj_t *b = box(ta, 0, 0, 52, 50);
        lv_obj_add_flag(b, LV_OBJ_FLAG_FLOATING);
        lv_obj_align(b, LV_ALIGN_RIGHT_MID, 54, 0);
        lv_obj_t *i = txt(b, IC_EYE, &ic24, T.text2); lv_obj_center(i);
        tap(b, eye, ta);
    }
    return ta;
}
