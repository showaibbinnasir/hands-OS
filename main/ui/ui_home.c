#include "ui.h"
#include "../games.h"
#include "../apps/store.h"
#include "../files/files.h"
#include "../media/media.h"
#include <stdlib.h>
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
    { "Videos", "Films and clips, in full screen", 0x2FCFB0, 0x0D6E7A },
    { "Weather", "Forecast for anywhere", 0xFFA85C, 0xC4553F },
    { "Games", "Seven games", 0xF2505A, 0x7E1F6E },
    { "Files", "Board storage and memory card", 0xFFC247, 0xB5651D },
    { "RoboStart", "Plug in a part and see it work. No code needed.", 0xFFAE00, 0xF08A00 },
    { "Agents", "Answer your AI agents from the desk", 0x8BD450, 0x2B8A50 },
    { "Remote", "Design your own controller. Drag, teach, play.", 0xF2604D, 0xC93E2C },
    { "App Store", "Get more games and tools", 0x1C9AD6, 0x1577A8 },
    { "Share", "Files from your PC, without a cable", 0xF4EFE6, 0xCFC3B2 },
};
#define GMAX (NGAME + INST_MAX)
/* the games in the row: the built-in ones, then the installed ones */
static int ng = NGAME; static uint8_t gi[INST_MAX];        // gi: which installed app
static const inst_t *g_inst(int i) { return i < NGAME ? NULL : st_inst + gi[i - NGAME]; }
static const char *g_name(int i) { return i < NGAME ? GAME[i].name : g_inst(i)->i.name; }
static const char *g_line(int i) { return i < NGAME ? GAME[i].line : g_inst(i)->i.line; }
static const char *g_count(void) { static char b[24]; snprintf(b, sizeof b, "%d games", ng); return b; }
static const lv_image_dsc_t *ICON[NAPP] = { &app_icon_0, &app_icon_1, &app_icon_2, &app_icon_3, &app_icon_4, &app_icon_5, &app_icon_6, &app_icon_7, &app_icon_8, &app_icon_9, &app_icon_10 };
static lv_obj_t *art_a, *art_b, *tile[NAPP], *icon[NAPP], *ring, *name_, *title, *line_, *open_, *cards, *card[3], *val[3];
static int pos, focus, shown = -1;       // pos: scroll position, 1000 per app
static lv_timer_t *art_t;
static lv_obj_t *row, *gc[GMAX]; static bool dark;
static void games_text(void); static void games_on(bool on);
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
        lv_image_set_scale(icon[i], 256 * s / BIG);            // the pictures are made for the big tile
        lv_obj_set_pos(icon[i], (s - 66) / 2, (s - 66) / 2);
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
static void videos_line(void) { char b[96]; videos_home(b, sizeof b); if (strcmp(lv_label_get_text(line_), b)) lv_label_set_text(line_, b); }
static void wx_line(void) { char b[96]; wx_home(b, sizeof b); if (strcmp(lv_label_get_text(line_), b)) lv_label_set_text(line_, b); }
static void files_line(void) { char b[96]; files_home(b, sizeof b); if (strcmp(lv_label_get_text(line_), b)) lv_label_set_text(line_, b); }
static void store_line(void) { char b[96]; store_home(b, sizeof b); if (strcmp(lv_label_get_text(line_), b)) lv_label_set_text(line_, b); }
static void agents_line(void) { char b[96]; agents_home(b, sizeof b); if (strcmp(lv_label_get_text(line_), b)) lv_label_set_text(line_, b); }
static void show_hero(int i)
{
    shown = i;
    lv_obj_t *all[] = { title, line_, open_ };
    lv_label_set_text(name_, APP[i].name);
    lv_label_set_text(title, APP[i].name); hero = false; lv_obj_set_style_text_font(title, fnt(F_HUGE, true), 0);
    lv_label_set_text(line_, APP[i].line);
    if (i == 1) music_line(); else mus_hero_show(false);
    if (i == 2) videos_line();
    if (i == 3) wx_line();
    if (i == 5) files_line();
    if (i == 7) agents_line();
    if (i == 9) store_line();
    if (i == 4) games_text();
    games_on(i == 4);
    lv_obj_set_flag(open_, LV_OBJ_FLAG_HIDDEN, i == 4);
    lv_obj_set_flag(cards, LV_OBJ_FLAG_HIDDEN, i != 0);
    lv_obj_set_width(line_, i == 4 ? 460 : 280);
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
/* ---- pictures of the games take turns behind the row ---- */
#define SHOW_MS 5200
static struct { lv_image_dsc_t d[2]; int now, slot, want; char name[28]; volatile bool busy, done; uint32_t since; } sl = { .now = -1 };        // now: the game whose picture is in d[slot]
static bool is_slide(const void *s) { return s == &sl.d[0] || s == &sl.d[1]; }
static const lv_image_dsc_t *backdrop(void) { return focus == 4 && sl.now >= 0 ? &sl.d[sl.slot] : &art_img[focus]; }
static void put(lv_obj_t *o, const void *s) { lv_image_set_src(o, s); lv_obj_set_x(o, is_slide(s) ? 0 : -28); }
static void art_done(lv_anim_t *a) { (void)a; put(art_a, lv_image_get_src(art_b)); lv_obj_add_flag(art_b, LV_OBJ_FLAG_HIDDEN); }
static void a_iopa(void *o, int32_t v) { lv_obj_set_style_image_opa(o, v, 0); }
static void art_go(lv_timer_t *t)
{
    (void)t;
    art_t = NULL;
    const lv_image_dsc_t *n = backdrop();
    if (!lv_obj_has_flag(art_b, LV_OBJ_FLAG_HIDDEN)) { lv_anim_delete(art_b, NULL); put(art_a, lv_image_get_src(art_b)); }
    if (lv_image_get_src(art_a) == n) { lv_obj_add_flag(art_b, LV_OBJ_FLAG_HIDDEN); return; }
    put(art_b, n);
    lv_obj_remove_flag(art_b, LV_OBJ_FLAG_HIDDEN);
    if (is_slide(n)) anim(art_b, a_iopa, 0, 255, 900, 0, art_done);
    else { anim(art_b, a_iopa, 0, 255, 480, 0, art_done); anim(art_b, a_x, -6, -28, 620, 0, NULL); }
    if (dark != is_slide(n)) { dark = is_slide(n); home_restyle(); bar_style(); }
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
static struct { char path[72]; int vol; uint32_t at, n; int i; } sf;        // the wanted picture, when it is inside an installed game
static void slide_job(void *u)
{
    (void)u;
    if (sf.n) {
        uint8_t *b = NULL; bool ok = false;
        if (plat_vol_hold(sf.vol)) { FILE *f = fopen(sf.path, "rb"); if (f) { b = BIG_ALLOC(sf.n); ok = b && !fseek(f, sf.at, SEEK_SET) && fread(b, 1, sf.n, f) == sf.n; fclose(f); } plat_vol_let(sf.vol); }
        if (ok) art_slide(&sl.d[!sl.slot], b, b + sf.n); else art_slide_free(&sl.d[!sl.slot]);
        if (b) BIG_FREE(b);
    } else art_slide(&sl.d[!sl.slot], GAME[sf.i].pic, GAME[sf.i].pic_end);
    __sync_synchronize(); sl.done = true;
}
static void slide_get(int i) { if (sl.busy) return; sl.busy = true; sl.done = false; sl.want = sf.i = i; sf.n = 0; const inst_t *t = g_inst(i); if (t) { strcpy(sf.path, t->path); sf.vol = t->vol; sf.at = t->cover_at; sf.n = t->cover_n; } plat_work(slide_job, NULL); }
static void games_text(void)
{
    int g = sl.now < 0 ? 0 : sl.now;
    lv_label_set_text(title, sl.now < 0 ? "Games" : g_name(g)); lv_label_set_text(line_, sl.now < 0 ? g_count() : g_line(g));
    lv_obj_set_style_text_font(title, fnt(F_BIG, true), 0);
    for (int i = 0; i < ng; i++) lv_obj_set_style_border_opa(gc[i], i == sl.now ? 255 : 0, 0);
}
static void slides(void)                     // several times a second while Games is in front
{
    static uint32_t held;        // when a finger was last down
    if (sl.busy && sl.done) {
        sl.busy = false;
        if (sl.want >= ng) { sl.since = lv_tick_get(); return; }         // it was taken away meanwhile
        if (!sl.d[!sl.slot].data) { sl.since = lv_tick_get(); if (sl.now >= 0) sl.now = sl.want; }
        if (sl.d[!sl.slot].data) { bool same = sl.now == sl.want; sl.slot = !sl.slot; sl.now = sl.want; snprintf(sl.name, sizeof sl.name, "%s", g_name(sl.now)); sl.since = lv_tick_get(); art_go(NULL); games_text(); if (lv_tick_elaps(held) > 4000) lv_obj_scroll_to_view(lv_obj_get_parent(gc[sl.now]), LV_ANIM_ON); if (!same) for (int k = 0; k < 2; k++) { lv_obj_t *o = k ? line_ : title; anim(o, a_ty, 14, 0, 420, k * 50, NULL); anim(o, a_opa, 0, 255, 320, k * 50, NULL); } }
        return;
    }
    if (lv_indev_get_state(lv_indev_get_next(NULL)) == LV_INDEV_STATE_PRESSED || panel_open()) held = lv_tick_get();
    if (sl.now < 0) slide_get(0);
    else if (lv_tick_elaps(sl.since) > SHOW_MS && lv_tick_elaps(held) > 1500 && lv_obj_has_flag(art_b, LV_OBJ_FLAG_HIDDEN)) slide_get((sl.now + 1) % ng);
}
static void games_on(bool on)
{
    if (on == !lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) return;
    lv_obj_set_flag(row, LV_OBJ_FLAG_HIDDEN, !on);
    sl.since = lv_tick_get();
    if (on) for (int i = 0; i < ng && i < 5; i++) { anim(gc[i], a_tx, 60, 0, 520, 90 + i * 55, NULL); anim(gc[i], a_opa, 0, 255, 340, 90 + i * 55, NULL); }
}
/* ---- into a game and back ---- */
static lv_obj_t *cover; static int g_play;
static void cover_gone(lv_anim_t *a) { lv_obj_delete(a->var); cover = NULL; }
static void game_watch(lv_timer_t *t)       // the screens stand still while a game runs, so this first happens when it is over
{
    if (plat_game_running()) return;
    lv_timer_delete(t);
    lv_display_trigger_activity(NULL);
    if (plat_game_problem()) toast(IC_WARNING_CIRCLE, T.danger, plat_game_problem());
    if (cover) anim(cover, a_opa, 255, 0, 320, 60, cover_gone);
}
static struct { char path[72], name[28]; int vol; } g_app;
static void game_go(lv_timer_t *t) { (void)t; if (g_play < 0) plat_app_start(g_app.path, g_app.vol, g_app.name); else plat_game_start(g_play); lv_timer_create(game_watch, 60, NULL); }
static void covered(lv_anim_t *a) { (void)a; lv_timer_set_repeat_count(lv_timer_create(game_go, 80, NULL), 1); }
static void play_as(int i, const char *name)
{
    if (cover) return;
    g_play = i;
    cover = box(lv_layer_top(), 0, 0, SW, SH); bg(cover, 0x05070C, 0); lv_obj_add_flag(cover, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *l = txt(cover, name, fnt(F_HEAD, true), 0xFFFFFF); lv_obj_align(l, LV_ALIGN_CENTER, 0, -14);
    l = txt(cover, "Loading", fnt(F_BODY, false), 0x9AA5BC); lv_obj_align(l, LV_ALIGN_CENTER, 0, 24);
    anim(cover, a_opa, 0, 255, 220, 0, covered);
}
void app_open(const char *path, int vol, const char *name)
{
    if (cover) return;
    snprintf(g_app.path, sizeof g_app.path, "%s", path); snprintf(g_app.name, sizeof g_app.name, "%s", name); g_app.vol = vol; play_as(-1, g_app.name);
}
static void play(int i) { if (i >= ng) return; const inst_t *t = g_inst(i); if (t) app_open(t->path, t->vol, t->i.name); else play_as(i, GAME[i].name); }
void ui_game_on(void)
{
    sl.now = -1; dark = false;
    lv_anim_delete(art_b, NULL); lv_obj_add_flag(art_b, LV_OBJ_FLAG_HIDDEN); put(art_b, &art_img[focus]); put(art_a, &art_img[focus]);
    if (!sl.busy) for (int k = 0; k < 2; k++) art_slide_free(&sl.d[k]);
    home_restyle(); bar_style(); if (focus == 4) games_text();
}
bool home_dark(void) { return dark && !page_any(); }
static void game_cb(lv_event_t *e) { play((intptr_t)lv_event_get_user_data(e)); }
static void launch(void)
{
    if (focus == 0) page_open(&PG_SETTINGS);
    else if (focus == 1) page_open(&PG_MUSIC);
    else if (focus == 2) page_open(&PG_VIDEOS);
    else if (focus == 3) page_open(&PG_WEATHER);
    else if (focus == 4) play(sl.now < 0 ? 0 : sl.now);
    else if (focus == 5) page_open(&PG_FILES);
    else if (focus == 6) page_open(&PG_ROBO);
    else if (focus == 7) page_open(&PG_AGENTS);
    else if (focus == 8) page_open(&PG_REMOTE);
    else if (focus == 9) page_open(&PG_STORE);
    else if (focus == 10) page_open(&PG_SHARE);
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

static bool g_have;
static void row_fill(void)
{
    lv_obj_clean(row); ng = NGAME; for (int i = 0; i < st_ninst; i++) if (st_inst[i].i.game) gi[ng++ - NGAME] = i;
    for (int i = 0; i < ng; i++) {
        lv_obj_t *c = gc[i] = box(row, X0 - 6 + i * 184, 0, 180, 140);
        lv_obj_t *r = box(c, 0, 0, 180, 108); lv_obj_t *m = lv_image_create(r); lv_obj_set_pos(m, 6, 6);
        gc[i] = r; lv_obj_set_style_border_width(r, 3, 0); lv_obj_set_style_radius(r, 21, 0); lv_obj_set_style_border_opa(r, 0, 0);
        const lv_image_dsc_t *d = i < NGAME ? (g_have ? &art_game[i] : NULL) : store_card(gi[i - NGAME]); if (d && d->header.magic) lv_image_set_src(m, d);
        txt(c, g_name(i), fnt(F_CAP, true), 0xFFFFFF); lv_obj_align(lv_obj_get_child(c, 1), LV_ALIGN_TOP_LEFT, 10, 110);
        lv_obj_set_style_opa(c, 170, LV_STATE_PRESSED);
        tap(c, game_cb, (void *)(intptr_t)i);
    }
}
void home_games(void)                         // an app was installed or removed, or the card went in or out
{
    static uint32_t was; uint32_t h = 7; for (int i = 0; i < st_ninst; i++) if (st_inst[i].i.game) { for (const char *p = st_inst[i].path; *p; p++) h = h * 31 + *p; h = h * 31 + (uint32_t)(uintptr_t)st_inst[i].card; }
    if (h == was || !row) return;
    was = h; if (sl.busy) sl.want = GMAX;            // that picture may belong to another place in the row now
    char now[28] = ""; if (sl.now >= 0) snprintf(now, sizeof now, "%s", sl.name);
    int x = lv_obj_get_scroll_x(row); row_fill(); lv_obj_update_layout(row); lv_obj_scroll_to_x(row, x, LV_ANIM_OFF);
    if (sl.now >= 0) { sl.now = -1; for (int i = 0; i < ng; i++) if (!strcmp(g_name(i), now)) sl.now = i; if (sl.now < 0) { art_go(NULL); sl.since = 0; } }
    home_restyle(); if (focus == 4) games_text();
}
void home_updates(int n)
{
    static lv_obj_t *o; static int was; if (n == was || !tile[9]) return;
    was = n; if (o) { lv_obj_delete(o); o = NULL; }
    if (n) { char s[8]; snprintf(s, sizeof s, "%d", n); o = box(tile[9], 0, 0, 28, 28); bg(o, 0xF2604D, 14); lv_obj_align(o, LV_ALIGN_TOP_RIGHT, -5, 5); lv_obj_t *l = txt(o, s, fnt(F_CAP, true), 0x17130B); lv_obj_center(l); }
}
void home_create(void)
{
    art_want(T.night, 0);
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
        lv_obj_set_style_image_recolor(icon[i], i == 6 || i >= 9 ? COL(0x17130B) : lv_color_white(), 0); lv_obj_set_style_image_recolor_opa(icon[i], 255, 0);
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
    row = box(h, 0, 334, SW, 140);
    lv_obj_add_flag(row, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN); lv_obj_remove_flag(row, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_scroll_dir(row, LV_DIR_HOR); lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF); lv_obj_set_style_pad_right(row, X0, 0);
    row_fill();
    home_restyle();
    place();
}
void home_restyle(void)
{
    bool nt = T.night || dark; uint32_t w = nt ? 0xFFFFFF : 0x111828;
    for (int i = 0; i < ng; i++) { lv_obj_set_style_border_color(gc[i], lv_color_white(), 0); lv_obj_set_style_text_color(lv_obj_get_child(lv_obj_get_parent(gc[i]), 1), COL(w), 0); lv_obj_set_style_text_font(lv_obj_get_child(lv_obj_get_parent(gc[i]), 1), fnt(LV_MIN(F_CAP, F_CAP + 2 - cfg.text_size), true), 0); }
    lv_obj_set_style_border_color(ring, COL(w), 0);
    lv_obj_set_style_text_color(name_, COL(w), 0); lv_obj_set_style_text_font(name_, fnt(F_SUB, false), 0);
    lv_obj_set_pos(name_, X0 + BIG + GAP + 4, Y0 + SM + 10);
    lv_obj_set_style_text_color(title, COL(w), 0); lv_obj_set_style_text_font(title, fnt(hero || focus == 4 ? F_BIG : F_HUGE, true), 0);
    lv_obj_set_pos(title, X0, 296 - lv_font_get_line_height(fnt(F_HUGE, true)));
    lv_obj_set_style_text_color(line_, COL(cfg.contrast == 2 ? w : nt ? 0xC3CDE2 : 0x3C475C), 0); lv_obj_set_style_text_font(line_, fnt(F_BODY, false), 0);
    lv_obj_set_width(line_, focus == 4 ? 460 : 280); lv_obj_set_pos(line_, X0, 304);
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
void home_tidy(void)                          // several times a second, also behind an app: the slideshow only keeps its pictures while Games is in front
{
    if (focus == 4 || sl.busy || art_t || (!sl.d[0].data && !sl.d[1].data) || is_slide(lv_image_get_src(art_a)) || !lv_obj_has_flag(art_b, LV_OBJ_FLAG_HIDDEN)) return;
    put(art_b, &art_img[focus]); sl.now = -1; for (int k = 0; k < 2; k++) art_slide_free(&sl.d[k]);
}
void home_art_theme(void) { art_want(T.night, focus); art_ask(); lv_anim_delete(art_b, NULL); lv_obj_add_flag(art_b, LV_OBJ_FLAG_HIDDEN); const lv_image_dsc_t *n = backdrop(); put(art_a, n); if (dark != is_slide(n)) { dark = is_slide(n); home_restyle(); bar_style(); } }
void home_tick(void)
{
    static int n; static bool have, asked; static uint32_t rev;
    if (rev != art_rev) { rev = art_rev; lv_obj_invalidate(art_a); lv_obj_invalidate(art_b); }
    art_ask();
    if (!asked) { asked = true; plat_work(art_cards, NULL); }
    if (!have && art_game[NGAME - 1].header.magic) { have = g_have = true; for (int i = 0; i < NGAME; i++) lv_image_set_src(lv_obj_get_child(gc[i], 0), &art_game[i]); }
    if (focus == 4 && !cover) slides();
    if (++n % 4) return;
    if (focus == 0) card_vals(); else if (focus == 1) music_line(); else if (focus == 2) videos_line();
    if (focus == 0) card_vals(); else if (focus == 1) music_line(); else if (focus == 2) videos_line(); else if (focus == 3) wx_line(); else if (focus == 5) files_line(); else if (focus == 7) agents_line(); else if (focus == 9) store_line(); }
void home_enter(void)
{
    home_art_theme();
    pos = focus * 1000; place(); shown = -1; set_focus(focus);
    for (int i = 0; i < NAPP; i++) { anim(tile[i], a_tx, 260 + i * 60, 0, 900, 80 + i * 55, NULL); anim(tile[i], a_opa, 0, 255, 420, 80 + i * 55, NULL); }
    anim(ring, a_opa, 0, 255, 500, 800, NULL);
}
