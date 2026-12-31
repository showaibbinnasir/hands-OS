#pragma once
#include "lvgl.h"
#include "icons.h"
#include "../plat.h"

#define SW 800
#define SH 480
#define BAR_H 38
#define NAPP 11

typedef struct {
    uint32_t bg, row, row_press, line, text, text2, accent, on_accent, danger, ok, panel, key, key2, key_press, field, card;
    bool night;
} theme_t;
extern theme_t T;
#define COL(x) lv_color_hex(x)

/* text steps: smaller number = smaller text; user's text size shifts them all */
enum { F_CAP = 1, F_BODY = 2, F_SUB = 3, F_TITLE = 4, F_HEAD = 5, F_BIG = 7, F_HUGE = 8 };
const lv_font_t *fnt(int step, bool semi);
extern lv_font_t ic18, ic24, ic32, ic56;
LV_FONT_DECLARE(clock_92)

/* core */
void ui_init(void);
void ui_loading_done(void);             // backgrounds decoded
void theme_compute(void);
void ui_refresh_all(void);              // theme / text settings changed
extern lv_obj_t *g_home, *g_pages, *g_over;

lv_obj_t *box(lv_obj_t *p, int x, int y, int w, int h);
lv_obj_t *txt(lv_obj_t *p, const char *s, const lv_font_t *f, uint32_t c);
void bg(lv_obj_t *o, uint32_t c, int radius);
void tap(lv_obj_t *o, lv_event_cb_t cb, void *u);
lv_obj_t *pill(lv_obj_t *p, const char *label, bool primary, lv_event_cb_t cb, void *u);

typedef void (*anim_cb)(void *var, int32_t v);
void anim(void *var, anim_cb f, int from, int to, int ms, int delay, lv_anim_completed_cb_t done);
void a_x(void *o, int32_t v); void a_y(void *o, int32_t v); void a_opa(void *o, int32_t v); void a_ty(void *o, int32_t v); void a_tx(void *o, int32_t v);
void enter_up(lv_obj_t *o, int i);      // staggered entrance
int32_t ease(const lv_anim_t *a);

/* pieces */
void toast(const char *icon, uint32_t color, const char *msg);
typedef void (*dlg_cb)(bool ok, void *u);
lv_obj_t *dialog(const char *icon, uint32_t color, const char *title, const char *msg, const char *ok, const char *cancel, dlg_cb cb, void *u);
bool dialog_any(void);
void sheet_join(const char *ssid);      // password entry; NULL = type the name too
void sheet_passkey(const char *who);
void sheets_event(const plat_ev_t *e);
void sheet_close(void);
void upd_tick(void);

lv_obj_t *kbd_field(lv_obj_t *p, const char *hint, bool secret, int max);
void kbd_open(lv_obj_t *ta, const char *enter, lv_event_cb_t on_enter);
void kbd_close(void);
bool kbd_is_open(void);

/* home / boot / panel / pages */
void boot_start(void);
void home_create(void); void home_restyle(void); void home_enter(void); void home_tick(void); void home_tile_rect(lv_area_t *a, uint32_t *c);
void home_art_theme(void); void home_tidy(void);
bool home_dark(void);                   // a picture of a game is behind everything
void ui_game_on(void);                  // called when a game has the screen: gives memory back
void panel_create(void); void panel_restyle(void); void panel_tick(void); void bar_show(bool on); void panel_close(void);

typedef struct { const char *title; void (*build)(lv_obj_t *body); void (*tick)(void); void (*closed)(void); bool full;
    bool (*up)(void);                   // Back was pressed: true if the page itself went one step up
    const char *(*name)(void), *(*up_name)(void); } page_t;     // full: dark, edge to edge, draws its own content; name, up_name: titles that change
extern const page_t PG_SHARE, PG_VIDEOS, PG_VIDEO;
extern const page_t PG_SETTINGS, PG_NETWORK, PG_WIFI, PG_BT, PG_DISPLAY, PG_VERSION, PG_MUSIC, PG_SONGS, PG_WEATHER, PG_PLACES, PG_FILES, PG_FOLDER, PG_PICTURE, PG_TEXT, PG_ROBO, PG_ROBO_PART, PG_ROBO_PINS, PG_AGENTS, PG_AGENT_REQ, PG_AGENT_LOG, PG_STORE, PG_STORE_APP, PG_REMOTE, PG_REMOTE_MAKE, PG_REMOTE_PLAY;
void page_open(const page_t *pg);       // from home: grows out of the tile; deeper: slides in
void page_deep(const page_t *const *chain, int n);
void page_back(void);
void page_rebuild(void);
void page_swap(int y, bool animate);     // new content in the same page, scrolled to y
bool page_any(void);
bool page_top(const page_t *pg);        // is this page the one in front?
bool page_dark(void);
extern bool page_entering;             // the page is being opened, not rebuilt
void pages_restyle(void);
void pages_tick(void);

/* music */
void mus_init(void); bool mus_has(void); bool mus_playing(void); void mus_line(char *b, size_t n);
lv_obj_t *mus_card(lv_obj_t *p, int x, int y, int w);
lv_obj_t *mus_hero(lv_obj_t *p, int cx, int cy, lv_event_cb_t open);      // round cover with its sound halo and controls, for the home screen
bool mus_hero_show(bool on); void mus_home(char *b, size_t n);
bool wx_home(char *b, size_t n);
bool panel_open(void); void bar_style(void); bool ui_asleep(void); void ui_wake(void);

/* files */
bool show_name(char *o, size_t n, const char *s);      // letters the fonts don't have become a single ?
void files_tick(void); void files_home(char *b, size_t n);

/* videos */
void video_watch(const char *path);      // opens the player
void videos_home(char *b, size_t n);

/* share */
void share_tick(void);

/* agents */
void agents_tick(void); void agents_home(char *b, size_t n);
lv_obj_t *spinner(lv_obj_t *p, int s);

/* app store */
void store_ui_tick(void);
const lv_image_dsc_t *store_card(int i);        // small picture of installed app i
void app_open(const char *path, int vol, const char *name);      // hands the screen to an installed app
void home_updates(int n);               // the number on the App Store's tile
void store_home(char *b, size_t n);
void home_games(void);                  // what is installed has changed

/* art */
extern lv_image_dsc_t art_img[NAPP], art_boot, art_game[];
void art_slide(lv_image_dsc_t *d, const uint8_t *a, const uint8_t *e); void art_slide_free(lv_image_dsc_t *d); void art_cards(void *u);    // slow: call from a worker
void art_load_boot(void);
void art_load_all(void);                // slow: call from a worker
void art_ask(void); void art_want(bool night, int first); bool art_stale(void); extern volatile uint32_t art_rev;
extern const lv_image_dsc_t app_icon_0, app_icon_1, app_icon_2, app_icon_3, app_icon_4, app_icon_5, app_icon_6, app_icon_7, app_icon_8, app_icon_9, app_icon_10, spr_dot_s, spr_dot_m, spr_dot_l, spr_glow;

const char *wifi_icon(int rssi);
