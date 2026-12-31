// App Store: everything that is on GitHub, one page per app, where to install it, and what is installed. Same look as RoboStart: flat warm boxes and big circles.
#include "ui.h"
#include "../apps/store.h"
#include "../files/files.h"
#include "../games.h"
#include "../video/video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
LV_FONT_DECLARE(fs_12) LV_FONT_DECLARE(fs_15)
#define AMB 0xFFAE00
#define INK 0x17130B
#define CRM 0xEDE6DB
#define TAU 0xC4BAB3
#define BLU 0x1C9AD6
#define CORAL 0xF2604D
#define GREEN 0x2FA866
#define MW 744
#define CW_ 656          // beside the rail
#define TW 156
#define TH 216
IN_BIG static lv_image_dsc_t d_cat[CAT_MAX], d_inst[INST_MAX], d_shot[2], d_card[INST_MAX];      // the pictures widgets point at; they follow when a list changes
static char cur[APP_ID]; static int view, spot; static uint32_t spot_at; static lv_obj_t *hero_; static uint32_t drawn;
bool plat_night(void) { return T.night; }

/* =============================================================== pieces */
static const lv_font_t *fit(int step, bool semi) { return fnt(LV_MIN(step, step + 1 - cfg.text_size), semi); }
static lv_obj_t *lab(lv_obj_t *p, int x, int y, int w, const char *s, const lv_font_t *f, uint32_t c) { lv_obj_t *l = txt(p, s, f, c); lv_obj_set_pos(l, x, y); if (w) { lv_obj_set_width(l, w); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(f)); } return l; }
static lv_obj_t *dot(lv_obj_t *p, int cx, int cy, int d, uint32_t c, int a) { lv_obj_t *o = box(p, cx - d / 2, cy - d / 2, d, d); bg(o, c, d / 2); lv_obj_set_style_bg_opa(o, a, 0); return o; }
static lv_obj_t *mark(lv_obj_t *p, int cx, int cy, const char *s, const lv_font_t *f, uint32_t c) { lv_obj_t *l = txt(p, s, f, c); lv_obj_update_layout(l); lv_obj_set_pos(l, cx - lv_obj_get_width(l) / 2, cy - lv_obj_get_height(l) / 2); return l; }
static uint32_t shade(uint32_t c, uint32_t to, int k) { return lv_color_to_u32(lv_color_mix(COL(to), COL(c), k)) & 0xFFFFFF; }
static void size_str(char *o, size_t n, uint64_t b)
{
    if (b < 1000 * 1024) snprintf(o, n, "%d KB", (int)((b + 1023) >> 10)); else if (b < 1000ull << 20) { int t = (b * 10) >> 20; snprintf(o, n, t < 100 ? "%d.%d MB" : "%d MB", t / 10, t % 10); } else { int t = (b * 10) >> 30; snprintf(o, n, "%d.%d GB", t / 10, t % 10); }
}
static void picture(lv_obj_t *p, int x, int y, int s, const lv_image_dsc_t *d, const app_info_t *i)        // an app's icon, or a colored tile with its first letter
{
    if (d->header.magic) { lv_obj_t *m = lv_image_create(p); lv_image_set_src(m, d); lv_image_set_scale(m, 256 * s / 96); lv_obj_set_pos(m, x - (96 - s) / 2, y - (96 - s) / 2); return; }
    lv_obj_t *o = box(p, x, y, s, s); bg(o, i->c1, s / 4); char c[2] = { i->name[0], 0 }; lv_obj_t *l = txt(o, c, fnt(F_BIG, true), INK); lv_obj_center(l);
}
static void open_app(const char *id)
{
    const inst_t *i = store_find(id); if (!i) { toast(IC_WARNING_CIRCLE, T.danger, "It isn't installed any more"); return; }
    if (i->i.api > APP_API) { dialog(IC_INFO, T.accent, i->i.name, "It needs a newer version of hands OS. Look in Settings, Version.", "OK", NULL, NULL, NULL); return; }
    app_open(i->path, i->vol, i->i.name);
}
static const cat_t *cat_of(const char *id) { for (int i = 0; i < st_ncat; i++) if (!strcmp(st_cat[i].i.id, id)) return st_cat + i; return NULL; }

/* =================================================== where should it go? */
static lv_obj_t *ask; IN_BIG static cat_t A; static lv_obj_t *a_free[2]; static bool a_measure;
static void ask_close(void) { if (ask) { lv_obj_delete(ask); ask = NULL; } }
static void ask_no(lv_event_t *e) { (void)e; lv_async_call((lv_async_cb_t)ask_close, NULL); }
static void no_space(const char *name, uint32_t need, int v, uint64_t free_)
{
    char a[16], b[16], m[200]; vol_t o; plat_vol_get(!v, &o); size_str(a, sizeof a, need); size_str(b, sizeof b, free_);
    bool other = o.ready && o.writable && (!o.measured || o.free >= need);
    snprintf(m, sizeof m, "%s needs %s, but %s has only %s left. %s", name, a, v == VOL_CARD ? "the memory card" : "the board", b, other ? v == VOL_CARD ? "Install it on the board, or delete something first." : "Install it on the memory card, or remove an app first." : v == VOL_CARD ? "Delete something in Files first." : "Remove an app first, or put a memory card in.");
    dialog(IC_WARNING_CIRCLE, T.danger, "Not enough space", m, "OK", NULL, NULL, NULL);
}
static void begin(const cat_t *c, int v, bool update)
{
    vol_t o; plat_vol_get(v, &o);
    if (!o.ready) { dialog(IC_SIM_CARD, T.danger, "No memory card", o.problem ? "This card can't be read. It needs to be formatted as FAT32." : "Put a memory card into the board first, or install it on the board.", "OK", NULL, NULL, NULL); return; }
    if (o.measured && o.free < store_need(c, v)) { no_space(c->i.name, store_need(c, v), v, o.free); return; }
    if (!store_install(c, v, update)) { toast(IC_INFO, T.accent, "Wait until the other downloads are finished"); return; }
}
static void ask_go(void *u) { int v = (intptr_t)u; vol_t o; plat_vol_get(v, &o); if (o.ready && !(o.measured && o.free < store_need(&A, v))) ask_close(); begin(&A, v, false); }       // stays open after an alert, so the other place is one tap away
static void ask_yes(lv_event_t *e) { lv_async_call(ask_go, lv_event_get_user_data(e)); }
static void ask_line(int v, char *b, size_t n) { vol_t o; plat_vol_get(v, &o); if (!o.ready) snprintf(b, n, "%s", o.problem ? "Not FAT32" : "No card in"); else if (!o.measured) snprintf(b, n, "Checking"); else { char s[16]; size_str(s, sizeof s, o.free); snprintf(b, n, o.free < store_need(&A, v) ? "Only %s free" : "%s free", s); } }
static void measure_job(void *u) { (void)u; for (int v = 0; v < NVOL; v++) if (plat_vol_hold(v)) { plat_vol_measure(v); plat_vol_let(v); } a_measure = false; }
static void ask_where(const cat_t *c)
{
    if (ask) return;
    A = *c; ask = box(lv_layer_top(), 0, 0, SW, SH); lv_obj_add_flag(ask, LV_OBJ_FLAG_CLICKABLE); lv_obj_set_style_bg_color(ask, lv_color_black(), 0); lv_obj_set_style_bg_opa(ask, 160, 0);
    lv_obj_t *q = box(ask, 90, 58, 620, 364); bg(q, T.night ? 0x1B2133 : 0xFFFFFF, 32); lv_obj_add_flag(q, LV_OBJ_FLAG_CLICKABLE); char s[80]; snprintf(s, sizeof s, "Where should %s go?", c->i.name);
    lv_obj_t *l = txt(q, s, fit(F_TITLE, true), T.text); lv_obj_align(l, LV_ALIGN_TOP_LEFT, 28, 24);
    lv_obj_t *x = box(q, 552, 18, 48, 48); bg(x, T.row_press, 24); lv_obj_t *xi = txt(x, IC_X, &ic24, T.text); lv_obj_center(xi); tap(x, ask_no, NULL);
    static const char *const N[2] = { "Board", "Memory card" }, *const IC[2] = { IC_CPU, IC_SIM_CARD }; static const uint32_t CC[2] = { AMB, BLU };
    for (int v = 0; v < 2; v++) {
        vol_t o; plat_vol_get(v, &o); bool ok = o.ready && !(o.measured && o.free < store_need(c, v)); uint32_t k = ok ? CC[v] : TAU;
        lv_obj_t *b = box(q, 24 + v * 292, 82, 280, 258); bg(b, k, 30); lv_obj_set_style_bg_color(b, COL(shade(k, INK, 40)), LV_STATE_PRESSED); dot(b, 140, 88, 122, shade(k, 0xFFFFFF, 80), 255); mark(b, 140, 88, IC[v], &ic56, INK);
        lab(b, 24, 164, 232, N[v], fit(F_SUB, true), INK); ask_line(v, s, sizeof s); a_free[v] = lab(b, 24, 198, 232, s, fit(F_BODY, false), INK); tap(b, ask_yes, (void *)(intptr_t)v); enter_up(b, v);
    }
    anim(ask, a_opa, 0, 255, 180, 0, NULL); if (!a_measure) { a_measure = true; plat_work(measure_job, NULL); }
}

/* ================================================= the button of an app */
enum { B_GET, B_UPDATE, B_OPEN, B_OLD, B_WAIT, B_LOAD, B_SAVE };
typedef struct { lv_obj_t *o, *l, *bar; int st, pct, w; bool dark; char id[APP_ID]; } btn_t; IN_BIG static btn_t bt[CAT_MAX + 2]; static int nbt;
static int act_of(const char *id, int *pct)
{
    const job_t_ *j = store_job(id); if (j && j->state != J_FAIL) { *pct = j->pct; return j->state == J_WAIT ? B_WAIT : j->state == J_GET ? B_LOAD : B_SAVE; }
    const inst_t *i = store_find(id); const cat_t *c = cat_of(id); *pct = 0;
    if (i && !(c && ver_newer(c->i.ver, i->i.ver) && c->i.api <= APP_API)) return B_OPEN;
    return c && c->i.api > APP_API ? B_OLD : i ? B_UPDATE : B_GET;
}
static void btn_draw(btn_t *b)
{
    int p, s = act_of(b->id, &p); if (s == b->st && p == b->pct) return;
    b->st = s; b->pct = p; char t[16]; snprintf(t, sizeof t, "%d%%", p); static const char *const N[] = { "Install", "Update", "Open", "Later", "Waiting", NULL, "Saving" };
    uint32_t c = s == B_GET ? AMB : s == B_UPDATE ? BLU : s == B_OPEN ? GREEN : T.night ? 0x323A50 : 0xD0D8E4; if (b->dark) c = INK; bg(b->o, c, lv_obj_get_style_height(b->o, 0) / 2); lv_obj_set_style_bg_color(b->o, COL(shade(c, b->dark ? 0xFFFFFF : INK, 45)), LV_STATE_PRESSED);
    lv_label_set_text(b->l, N[s] ? N[s] : t); lv_obj_set_style_text_color(b->l, COL(b->dark ? 0xFFFFFF : s <= B_OPEN ? INK : T.text), 0); lv_obj_set_width(b->bar, s == B_LOAD ? LV_MAX(b->w * p / 100, lv_obj_get_style_height(b->o, 0)) : 0); lv_obj_set_flag(b->bar, LV_OBJ_FLAG_HIDDEN, s != B_LOAD);
}
static void act_async(void *u)
{
    char id[APP_ID]; snprintf(id, sizeof id, "%s", (char *)u); free(u); int p, s = act_of(id, &p); const cat_t *c = cat_of(id); const inst_t *i = store_find(id);
    if (s == B_OPEN) open_app(id);
    else if (s == B_GET && c) { if (!store_job(id)) ask_where(c); }
    else if (s == B_UPDATE && c && i) begin(c, i->vol, true);           // stays where it is
    else if (s == B_OLD) dialog(IC_INFO, T.accent, c->i.name, "It needs a newer version of hands OS. Look in Settings, Version.", "OK", NULL, NULL, NULL);
    else if (s == B_WAIT || s == B_LOAD) { job_t_ *j = store_job(id); if (j) { j->stop = true; toast(IC_X, T.accent, "Download stopped"); } }
}
static void act_cb(lv_event_t *e) { btn_t *b = lv_event_get_user_data(e); char *s = malloc(APP_ID); if (s) { memcpy(s, b->id, APP_ID); lv_async_call(act_async, s); } }
static void button(lv_obj_t *p, int x, int y, int w, int h, const char *id, int font)
{
    if (nbt >= CAT_MAX + 2) return;
    btn_t *b = bt + nbt++; *b = (btn_t){ .st = -1, .w = w, .dark = font == F_BODY }; snprintf(b->id, sizeof b->id, "%s", id); b->o = box(p, x, y, w, h); lv_obj_set_style_clip_corner(b->o, true, 0); bg(b->o, AMB, h / 2);
    b->bar = box(b->o, 0, 0, 0, h); bg(b->bar, BLU, h / 2); b->l = txt(b->o, "", fit(font, true), INK); lv_obj_center(b->l); lv_obj_set_ext_click_area(b->o, 8); tap(b->o, act_cb, b); btn_draw(b);
}

/* ============================================================== updates */
static char all_id[INST_MAX][APP_ID]; static int all_n, all_k;       // "Update all": one after the other
static int updates(const cat_t **one) { int n = 0; for (int i = 0; i < st_ninst; i++) { const cat_t *c = store_newer(st_inst + i); if (c && !store_job(c->i.id)) { if (!n && one) *one = c; n++; } } return n; }
static void all_go(void *u) { (void)u; if (all_k < all_n) return; all_n = all_k = 0; for (int i = 0; i < st_ninst; i++) { const cat_t *c = store_newer(st_inst + i); if (c && !store_job(c->i.id)) strcpy(all_id[all_n++], c->i.id); } }
static void all_cb(lv_event_t *e) { (void)e; lv_async_call(all_go, NULL); }
static void all_tick(void)
{
    if (all_k >= all_n || dialog_any()) return;
    const inst_t *i = store_find(all_id[all_k]); const cat_t *c = i ? store_newer(i) : NULL; if (!c || store_job(c->i.id)) { all_k++; return; }
    for (int k = 0; k < JOBS; k++) if (st_job[k].state != J_FREE && st_job[k].state != J_DONE) return;
    begin(c, i->vol, true); all_k++;
}
static void redo_top(void *u);
static void mine_cb(lv_event_t *e) { (void)e; if (view == 3) return; view = 3; lv_async_call(redo_top, NULL); }
static void band(lv_obj_t *b)
{
    const cat_t *c = NULL; int n = updates(&c); if (!n) return;
    char s[60], t[60]; if (n == 1) { snprintf(s, sizeof s, "Update for %s", c->i.name); snprintf(t, sizeof t, "Version %s is in the store", c->i.ver); } else { snprintf(s, sizeof s, "%d updates are ready", n); snprintf(t, sizeof t, "New versions of your apps"); }
    lv_obj_t *q = box(b, 0, 0, CW_, 84); bg(q, BLU, 26); tap(q, mine_cb, NULL); dot(q, 46, 42, 58, shade(BLU, 0xFFFFFF, 90), 255); mark(q, 46, 42, IC_ARROWS_CLOCKWISE, &ic32, INK);
    const lv_font_t *f1 = fit(F_BODY, true), *f2 = fit(F_CAP, false); int y = (84 - lv_font_get_line_height(f1) - lv_font_get_line_height(f2)) / 2, w = n == 1 ? 120 : 160; lab(q, 88, y, CW_ - 88 - w - 32, s, f1, INK); lab(q, 88, y + lv_font_get_line_height(f1), CW_ - 88 - w - 32, t, f2, INK);
    lv_obj_t *g = box(q, CW_ - w - 17, 17, w, 50); bg(g, INK, 25); lv_obj_set_style_bg_color(g, COL(shade(INK, 0xFFFFFF, 45)), LV_STATE_PRESSED); lv_obj_t *l = txt(g, n == 1 ? "Update" : "Update all", fit(F_BODY, true), 0xFFFFFF); lv_obj_center(l); lv_obj_set_ext_click_area(g, 8); tap(g, all_cb, NULL);
}

/* ============================================================ the store */
static void detail_cb(lv_event_t *e) { snprintf(cur, sizeof cur, "%s", st_cat[(intptr_t)lv_event_get_user_data(e)].i.id); const cat_t *c = cat_of(cur); store_want_shots(c); page_open(&PG_STORE_APP); }
static void redo(void *u) { (void)u; page_rebuild(); }
static void redo_top(void *u) { (void)u; page_swap(0, true); }
static void rail_cb(lv_event_t *e) { int v = (intptr_t)lv_event_get_user_data(e); if (v == view) return; view = v; lv_async_call(redo_top, NULL); }
static void again_cb(lv_event_t *e) { (void)e; store_refresh(true); lv_async_call(redo, NULL); }
static void wifi_cb(lv_event_t *e) { (void)e; page_open(&PG_WIFI); }
static lv_obj_t *wide(lv_obj_t *p, int x, int y, int w, const char *s, uint32_t c, uint32_t t, lv_event_cb_t cb) { lv_obj_t *b = box(p, x, y, w, 56); bg(b, c, 28); lv_obj_set_style_bg_color(b, COL(shade(c, INK, 40)), LV_STATE_PRESSED); lv_obj_t *l = txt(b, s, fit(F_BODY, true), t); lv_obj_center(l); tap(b, cb, NULL); return b; }
static bool visit; static void c_store(void) { visit = false; view = 0; hero_ = NULL; }
static void list_mine(lv_obj_t *b);
/* the rail on the left, the same as in handsDeveloper */
static void rail(lv_obj_t *b)
{
    static const struct { const char *n, *i; } R[4] = { { "Store", IC_STOREFRONT }, { "Games", IC_GAME_CONTROLLER }, { "Tools", IC_SLIDERS_HORIZONTAL }, { "My apps", IC_SQUARES_FOUR } };
    for (int k = 0; k < 4; k++) {
        lv_obj_t *o = box(lv_obj_get_parent(b), 18, 98 + k * 92, 84, 88); tap(o, rail_cb, (void *)(intptr_t)k); lv_obj_t *d = dot(o, 42, 30, 52, k == view ? AMB : T.row, 255); lv_obj_set_style_bg_color(o, COL(T.row), LV_STATE_PRESSED); lv_obj_set_style_radius(o, 22, 0); lv_obj_set_style_bg_opa(o, 255, LV_STATE_PRESSED);
        lv_obj_t *l = txt(d, R[k].i, &ic24, k == view ? INK : T.text); lv_obj_center(l); l = txt(o, R[k].n, &fs_15, k == view ? T.text : T.text2); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 62);
        int u = k == 3 ? updates(NULL) : 0; if (u) { char s[8]; snprintf(s, sizeof s, "%d", u); lv_obj_t *r = dot(o, 64, 13, 26, CORAL, 255); l = txt(r, s, &fs_15, INK); lv_obj_center(l); }
    }
    lv_obj_set_style_pad_left(b, 116, 0); lv_obj_set_style_pad_right(b, 28, 0);
}
/* the newest apps take turns in the big box */
static void hero_fill(void)
{
    int keep = nbt, n = LV_MIN(st_ncat, 3); if (!hero_ || !n) return;
    spot %= n; spot_at = lv_tick_get(); lv_obj_clean(hero_); nbt = 0; const cat_t *c = st_cat + spot; const app_info_t *i = &c->i;
    lv_obj_t *h = box(hero_, 0, 0, CW_, 190); bg(h, i->c1, 30); lv_obj_set_style_clip_corner(h, true, 0); lv_obj_set_style_bg_color(h, COL(shade(i->c1, INK, 30)), LV_STATE_PRESSED); tap(h, detail_cb, (void *)(intptr_t)spot);
    dot(h, 530, 95, 272, shade(i->c1, 0xFFFFFF, 60), 255); dot(h, 530, 95, 180, shade(i->c1, 0xFFFFFF, 130), 255); dot(h, 378, 160, 40, INK, 255); dot(h, 632, 28, 34, CRM, 255); picture(h, 482, 47, 96, d_cat + spot, i);
    lab(h, 28, 22, 340, i->name, fit(F_BIG, true), INK); bool two = strlen(i->line) > 30; const lv_font_t *lf = two ? fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size), false) : fit(F_BODY, false); lv_obj_t *l = lab(h, 30, 74, two ? 300 : 340, i->line, lf, INK); if (two) lv_obj_set_height(l, 2 * lv_font_get_line_height(lf)); button(h, 28, 122, 150, 52, i->id, F_BODY);
    int w = 0; for (int k = 0; k < n; k++) w += (k == spot ? 28 : 9) + 8;
    for (int k = 0, x = (CW_ - w + 8) / 2; k < n; k++) { int z = k == spot ? 28 : 9; lv_obj_t *o = box(hero_, x, 198, z, 9); bg(o, k == spot ? AMB : T.row_press, 4); x += z + 8; }
    nbt = LV_MAX(keep, nbt);
}
static void tile(lv_obj_t *p, int x, int y, int k)
{
    const app_info_t *i = &st_cat[k].i; lv_obj_t *o = box(p, x, y, TW, TH); bg(o, T.row, 26); lv_obj_set_style_bg_color(o, COL(T.row_press), LV_STATE_PRESSED); lv_obj_set_style_clip_corner(o, true, 0); tap(o, detail_cb, (void *)(intptr_t)k);
    lv_obj_t *t = box(o, 0, 0, TW, 96); bg(t, i->c1, 0); dot(t, TW / 2, 48, 118, shade(i->c1, 0xFFFFFF, 64), 255); picture(t, TW / 2 - 32, 16, 64, d_cat + k, i); lv_obj_add_flag(t, LV_OBJ_FLAG_EVENT_BUBBLE);
    const lv_font_t *a = fit(F_BODY, true); lv_obj_t *l = lab(o, 12, 102, TW - 24, i->name, a, T.text); if (lv_font_get_line_height(a) > 26) lv_obj_set_style_text_font(l, fnt(F_CAP, true), 0); l = lab(o, 12, 127, TW - 20, i->line, &fs_12, T.text2); lv_obj_set_height(l, 2 * lv_font_get_line_height(&fs_12)); button(o, 12, 162, TW - 24, 42, i->id, F_CAP);
}
static void shelf(lv_obj_t *b, const char *name, bool game)
{
    int n = 0; for (int k = 0; k < st_ncat; k++) n += st_cat[k].i.game == game; if (!n) return;
    lv_obj_t *l = txt(b, name, fit(F_SUB, true), T.text); lv_obj_set_width(l, CW_ - 8); lv_obj_t *r = box(b, 0, 0, CW_, TH); lv_obj_add_flag(r, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE); lv_obj_remove_flag(r, LV_OBJ_FLAG_GESTURE_BUBBLE | LV_OBJ_FLAG_SCROLL_CHAIN_HOR); lv_obj_set_scroll_dir(r, LV_DIR_HOR); lv_obj_set_scrollbar_mode(r, LV_SCROLLBAR_MODE_OFF); lv_obj_set_scroll_snap_x(r, LV_SCROLL_SNAP_START); lv_obj_set_style_radius(r, 26, 0); lv_obj_set_style_clip_corner(r, n > 4, 0);
    for (int k = 0, x = 0; k < st_ncat; k++) if (st_cat[k].i.game == game) { tile(r, x, 0, k); x += TW + 10; }
}
static void b_store(lv_obj_t *b)
{
    nbt = 0; drawn = st_rev; hero_ = NULL; rail(b);
    if (!visit) { visit = true; store_refresh(false); }
    if (view == 3) { list_mine(b); return; }
    if (!st_ncat) {
        if (st_state == ST_LOADING || st_state == ST_NONE) { lv_obj_t *f = box(b, 0, 0, CW_, 330); lv_obj_t *s = spinner(f, 54); lv_obj_align(s, LV_ALIGN_CENTER, 0, -24); lv_obj_t *l = txt(f, "Opening the store", fnt(F_BODY, false), T.text2); lv_obj_align(l, LV_ALIGN_CENTER, 0, 40); return; }
        bool off = st_state == ST_OFFLINE; lv_obj_t *f = box(b, 0, 0, CW_, 348); bg(f, BLU, 30); lv_obj_set_style_clip_corner(f, true, 0); dot(f, 530, 160, 260, shade(BLU, 0xFFFFFF, 60), 255); dot(f, 410, 296, 64, AMB, 255); dot(f, 626, 34, 40, CORAL, 255); mark(f, 530, 160, off ? IC_WIFI_SLASH : IC_WARNING_CIRCLE, &ic56, INK);
        lab(f, 32, 40, 380, off ? "No internet" : "Can't reach the store", fit(F_HEAD, true), INK); lv_obj_t *l = txt(f, off ? "Connect to Wi-Fi to see all the apps. What you installed still works. It is in My apps." : "GitHub didn't answer. Check the internet connection and try again.", fit(F_BODY, false), INK); lv_obj_set_pos(l, 32, 96); lv_obj_set_width(l, 340);
        wide(f, 32, 264, 160, "Try again", INK, 0xFFFFFF, again_cb); if (off) wide(f, 204, 264, 130, "Wi-Fi", CRM, INK, wifi_cb); return;
    }
    if (!view) { band(b); hero_ = box(b, 0, 0, CW_, 210); hero_fill(); shelf(b, "Games", true); shelf(b, "Tools", false); return; }
    int n = 0; lv_obj_t *r = NULL; for (int k = 0; k < st_ncat; k++) if (st_cat[k].i.game == (view == 1)) { if (n % 4 == 0) r = box(b, 0, 0, CW_, TH); tile(r, n % 4 * (TW + 10), 0, k); n++; }
}
static void t_store(void);
static void t_btns(void)
{
    for (int i = 0; i < nbt; i++) btn_draw(bt + i);
    if (drawn != st_rev && lv_indev_get_state(lv_indev_get_next(NULL)) != LV_INDEV_STATE_PRESSED) page_rebuild();
}

static void t_store(void) { t_btns(); if (hero_ && !ask && !dialog_any() && st_ncat > 1 && lv_tick_elaps(spot_at) > 6000 && lv_indev_get_state(lv_indev_get_next(NULL)) != LV_INDEV_STATE_PRESSED) { spot++; hero_fill(); if (hero_) anim(lv_obj_get_child(hero_, 0), a_opa, 90, 255, 260, 0, NULL); } }

/* ========================================================== one app */
static void rm_yes(bool ok, void *u) { (void)u; const inst_t *i = store_find(cur); if (ok && i) store_remove(i); }
static void rm_ask(const char *id) { const inst_t *i = store_find(id); if (!i) return; snprintf(cur, sizeof cur, "%s", id); char q[60]; snprintf(q, sizeof q, "Remove %s?", i->i.name); dialog(IC_TRASH, T.danger, q, i->vol == VOL_CARD ? "It will be deleted from the memory card. You can install it again from the store." : "It will be deleted from the board. You can install it again from the store.", "Remove", "Cancel", rm_yes, NULL); }
static void rm_cb(lv_event_t *e) { (void)e; rm_ask(cur); }
static void fact(lv_obj_t *p, int x, int w, const char *k, const char *v) { lv_obj_t *o = box(p, x, 0, w, 72); bg(o, T.row, 22); lv_obj_t *l = txt(o, k, &fs_15, T.text2); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 12); l = txt(o, v, fit(F_BODY, true), T.text); lv_obj_align(l, LV_ALIGN_BOTTOM_MID, 0, -10); }
static void b_app(lv_obj_t *b)
{
    nbt = 0; drawn = st_rev; const cat_t *c = cat_of(cur); if (!c) return;
    const app_info_t *i = &c->i; const inst_t *in = store_find(cur); lv_obj_t *h = box(b, 0, 0, MW, 176); bg(h, i->c1, 30); lv_obj_set_style_clip_corner(h, true, 0); dot(h, 92, 88, 236, shade(i->c1, 0xFFFFFF, 60), 255); dot(h, 92, 88, 148, shade(i->c1, 0xFFFFFF, 130), 255); dot(h, 704, 168, 90, shade(i->c1, INK, 40), 255); picture(h, 44, 40, 96, d_cat + (c - st_cat), i);
    lab(h, 232, 20, 480, i->name, fit(F_BIG, true), INK); lab(h, 234, 72, 480, i->line, fit(F_BODY, false), INK); button(h, 232, 108, 180, 52, i->id, F_BODY);
    if (in) { lv_obj_t *o = box(h, 424, 108, 52, 52); bg(o, INK, 26); lv_obj_t *l = txt(o, IC_TRASH, &ic24, 0xFFFFFF); lv_obj_center(l); lv_obj_set_style_bg_color(o, COL(CORAL), LV_STATE_PRESSED); tap(o, rm_cb, NULL); }
    lv_obj_t *f = box(b, 0, 0, MW, 72); char s[20]; size_str(s, sizeof s, c->size); fact(f, 0, 180, "Kind", i->game ? "Game" : "Tool"); fact(f, 188, 180, "Size", s); char ve[28]; const cat_t *nw = in ? store_newer(in) : NULL; if (nw) snprintf(ve, sizeof ve, "%s to %s", in->i.ver, nw->i.ver); else snprintf(ve, sizeof ve, "%s", i->ver); fact(f, 376, 180, nw ? "Update" : "Version", ve); fact(f, 564, 180, "Installed on", in ? in->vol == VOL_CARD ? "Memory card" : "Board" : "Not yet");
    if (c->shots) { lv_obj_t *r = box(b, 0, 0, MW, 220); for (int k = 0; k < 2 && k < c->shots; k++) { lv_obj_t *o = box(r, k * 376, 0, 368, 220); bg(o, T.row, 22); lv_obj_set_style_clip_corner(o, true, 0); if (d_shot[k].header.magic) { lv_obj_t *m = lv_image_create(o); lv_image_set_src(m, d_shot + k); lv_image_set_scale(m, 197); lv_obj_center(m); } else { lv_obj_t *w = spinner(o, 34); lv_obj_center(w); } } }
    lv_obj_t *l = txt(b, c->about, fit(F_BODY, false), T.text); lv_obj_set_width(l, MW - 24); lv_obj_set_style_pad_top(l, 6, 0); char m[60]; snprintf(m, sizeof m, "Made by %s", i->maker); l = txt(b, m, fnt(F_CAP, false), T.text2); lv_obj_set_width(l, MW - 24);
}
static void c_app(void) { for (int i = 0; i < 2; i++) d_shot[i].header.magic = 0; store_want_shots(NULL); }
static const char *n_app(void) { const cat_t *c = cat_of(cur); return c ? c->i.name : "App"; }

/* ============================================================== my apps */
static void del_cb(lv_event_t *e) { rm_ask(st_inst[(intptr_t)lv_event_get_user_data(e)].i.id); }
static void list_mine(lv_obj_t *b)
{
    lv_obj_t *r = box(b, 0, 0, CW_, 84); static const uint32_t CC[2] = { AMB, BLU };
    for (int v = 0; v < 2; v++) {
        vol_t o; plat_vol_get(v, &o); int n = 0; for (int i = 0; i < st_ninst; i++) n += st_inst[i].vol == v; char s[48], a[16]; lv_obj_t *q = box(r, v * 333, 0, 323, 84); bg(q, o.ready ? CC[v] : TAU, 26); dot(q, 46, 42, 58, shade(o.ready ? CC[v] : TAU, 0xFFFFFF, 90), 255); mark(q, 46, 42, v ? IC_SIM_CARD : IC_CPU, &ic32, INK);
        size_str(a, sizeof a, o.free); if (!o.ready) snprintf(s, sizeof s, "%s", o.problem ? "Not FAT32" : "No card in"); else if (o.measured) snprintf(s, sizeof s, "%d %s, %s free", n, n == 1 ? "app" : "apps", a); else snprintf(s, sizeof s, "%d %s", n, n == 1 ? "app" : "apps");
        const lv_font_t *f1 = fit(F_BODY, true), *f2 = fit(F_CAP, false); int y = (84 - lv_font_get_line_height(f1) - lv_font_get_line_height(f2)) / 2; lab(q, 88, y, 228, v ? "Memory card" : "Board", f1, INK); lab(q, 88, y + lv_font_get_line_height(f1), 228, s, f2, INK);
    }
    band(b);
    for (int k = 0; k < st_ninst * 2; k++) {                // the ones with an update come first
        int i = k % st_ninst; const inst_t *t = st_inst + i; const cat_t *nw = store_newer(t); if ((nw ? 0 : 1) != k / st_ninst) continue;
        char s[70], z[16]; size_str(z, sizeof z, t->size); const char *on = t->vol == VOL_CARD ? "memory card" : "board"; if (nw) snprintf(s, sizeof s, "Version %s to %s, on the %s", t->i.ver, nw->i.ver, on); else snprintf(s, sizeof s, "Version %s, %s on the %s", t->i.ver, z, on); lv_obj_t *o = box(b, 0, 0, CW_, 88); bg(o, T.row, 26); picture(o, 14, 12, 64, d_inst + i, &t->i);
        const lv_font_t *f1 = fit(F_BODY, true), *f2 = fit(F_CAP, false); int y = (88 - lv_font_get_line_height(f1) - lv_font_get_line_height(f2)) / 2; lab(o, 94, y, 330, t->i.name, f1, T.text); lab(o, 94, y + lv_font_get_line_height(f1), 330, s, f2, T.text2);
        button(o, 462, 19, 116, 50, t->i.id, F_BODY); bt[nbt - 1].dark = false; bt[nbt - 1].st = -1; btn_draw(bt + nbt - 1);
        lv_obj_t *g = box(o, 590, 19, 50, 50); bg(g, T.row_press, 25); lv_obj_set_style_bg_color(g, COL(CORAL), LV_STATE_PRESSED); lv_obj_t *l = txt(g, IC_TRASH, &ic24, T.text); lv_obj_center(l); tap(g, del_cb, (void *)(intptr_t)i);
    }
    if (!st_ninst) { lv_obj_t *o = box(b, 0, 0, CW_, 200); lv_obj_t *l = txt(o, "Nothing installed yet", fnt(F_SUB, true), T.text); lv_obj_align(l, LV_ALIGN_CENTER, 0, -14); l = txt(o, "Apps from the store appear here.", fnt(F_BODY, false), T.text2); lv_obj_align(l, LV_ALIGN_CENTER, 0, 20); }
}
const page_t PG_STORE = { .title = "App Store", .build = b_store, .tick = t_store, .closed = c_store }, PG_STORE_APP = { .title = "App", .build = b_app, .tick = t_btns, .closed = c_app, .name = n_app };

/* ======================================== always running, several times a second */
static void dsc(lv_image_dsc_t *d, const uint32_t *px, int w, int h, int stride) { *d = (lv_image_dsc_t){ .header = { .magic = px ? LV_IMAGE_HEADER_MAGIC : 0, .cf = LV_COLOR_FORMAT_ARGB8888, .w = w, .h = h, .stride = stride }, .data_size = stride * h, .data = (const uint8_t *)px }; }
/* new versions are looked for by themselves, and told once */
static void watch(void)
{
    static uint32_t last, n; if (++n % 40) return;
    vp_t v; vp_get(&v); if (v.on || ui_asleep()) return;
    if (st_scanned && st_ninst && lv_tick_get() > 40000 && (!last || lv_tick_elaps(last) > 30 * 60000) && plat_online()) { last = lv_tick_get(); store_watch(); }
    const cat_t *c = NULL; int k = updates(&c); if (!k || dialog_any()) return;
    static uint32_t told[64]; static uint8_t at; bool news = false;
    for (int i = 0; i < st_ninst; i++) {
        const cat_t *u = store_newer(st_inst + i); if (!u) continue;
        uint32_t x = 7; bool old = false; for (const char *p = u->i.id; *p; p++) x = x * 31 + *p; for (const char *p = u->i.ver; *p; p++) x = x * 31 + *p;
        for (int q = 0; q < 64; q++) old |= told[q] == x;
        if (!old) { told[at++ % 64] = x; news = true; }
    }
    if (!news || visit) return;
    char s[70]; if (k == 1) snprintf(s, sizeof s, "%s has an update", c->i.name); else snprintf(s, sizeof s, "%d apps have an update", k);
    toast(IC_ARROWS_CLOCKWISE, T.accent, s);
}
void store_home(char *b, size_t n) { const cat_t *c = NULL; int k = updates(&c); if (!k) snprintf(b, n, "Get more games and tools"); else if (k == 1) snprintf(b, n, "Update for %s", c->i.name); else snprintf(b, n, "%d updates are ready", k); }
const lv_image_dsc_t *store_card(int i) { return d_card + i; }
void store_ui_tick(void)
{
    static uint32_t seen, n; static uint32_t since[JOBS];
    vol_t v; if (!st_scanned && n++ % 8 == 0) { plat_vol_get(VOL_BOARD, &v); if (v.ready) store_scan(); }
    store_tick();
    if (seen != st_rev) {
        seen = st_rev;
        for (int i = 0; i < CAT_MAX; i++) dsc(d_cat + i, st_icons && i < st_ncat && (i + 1) * 96 <= st_icons_w ? st_icons + i * 96 : NULL, 96, 96, st_icons_w * 4);
        for (int i = 0; i < INST_MAX; i++) { bool on = i < st_ninst; dsc(d_inst + i, on ? st_inst[i].icon : NULL, 96, 96, 96 * 4); dsc(d_card + i, on ? st_inst[i].card : NULL, CARD_W, CARD_H, CARD_W * 4); }
        for (int i = 0; i < 2; i++) d_shot[i] = (lv_image_dsc_t){ .header = { .magic = st_shot[i] ? LV_IMAGE_HEADER_MAGIC : 0, .cf = LV_COLOR_FORMAT_RGB565, .w = SHOT_W, .h = SHOT_H, .stride = SHOT_W * 2 }, .data_size = SHOT_W * SHOT_H * 2, .data = (const uint8_t *)st_shot[i] };
        home_games(); home_updates(updates(NULL)); store_free_old();
    }
    all_tick(); watch();
    for (int i = 0; i < JOBS; i++) {
        job_t_ *j = st_job + i; char s[80];
        if (j->state == J_DONE) {
            if (!since[i]) { since[i] = lv_tick_get() | 1; store_scan(); }
            const inst_t *t = store_find(j->c.i.id); if (!(t && !strcmp(t->i.ver, j->c.i.ver)) && lv_tick_elaps(since[i]) < 6000) continue;
            snprintf(s, sizeof s, j->update ? "%s is up to date" : j->c.i.game ? "%s is ready. It is in Games too." : "%s is ready", j->c.i.name); toast(IC_CHECK_CIRCLE, T.ok, s); since[i] = 0; j->state = J_FREE; st_rev++;
        } else if (j->state == J_FAIL) {
            if (j->msg[0]) { if (!strcmp(j->msg, "There is not enough space.")) { vol_t o; plat_vol_get(j->vol, &o); no_space(j->c.i.name, store_need(&j->c, j->vol), j->vol, o.free); } else { snprintf(s, sizeof s, "%s wasn't installed", j->c.i.name); dialog(IC_WARNING_CIRCLE, T.danger, s, j->msg, "OK", NULL, NULL, NULL); } }
            since[i] = 0; j->state = J_FREE; st_rev++; all_n = all_k = 0;
        }
    }
    if (ask) for (int i = 0; i < 2; i++) { char s[40]; ask_line(i, s, sizeof s); if (strcmp(lv_label_get_text(a_free[i]), s)) lv_label_set_text(a_free[i], s); }
}
