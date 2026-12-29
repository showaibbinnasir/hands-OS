// Share: files from a PC on the same Wi-Fi. The board can be found while this page is in front, asks where to save, and shows how far it is.
#include "ui.h"
#include "../share/share.h"
#include "../files/files.h"
#include "../agents/agents.h"
#include <stdio.h>
#include <string.h>
#define MW 744
#define MH 366
#define AMB 0xFFAE00
#define INK 0x17130B
#define CRM 0xEDE6DB
#define BLU 0x1C9AD6
#define COR 0xF2604D
#define GRN 0x2FA866
#define NEW_MS 700
static share_t S; static wifi_info_t W; static uint32_t rev_, seen; static uint8_t drawn, net_; static lv_obj_t *stop_q;
static lv_obj_t *wave[2], *bar_, *pct_, *what_, *how_, *left_; static uint32_t sp_at; static uint64_t sp_got; static float speed;
static const lv_font_t *fit(int step, bool semi) { return fnt(LV_MIN(step, step + 1 - cfg.text_size), semi); }        // fixed places: very large text stops growing here
static lv_obj_t *lab(lv_obj_t *p, int x, int y, int w, const char *s, const lv_font_t *f, uint32_t c) { lv_obj_t *l = txt(p, s, f, c); lv_obj_set_pos(l, x, y); if (w) { lv_obj_set_width(l, w); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(f)); } return l; }
static lv_obj_t *dot(lv_obj_t *p, int cx, int cy, int d, uint32_t c, int a) { lv_obj_t *o = box(p, cx - d / 2, cy - d / 2, d, d); bg(o, c, LV_RADIUS_CIRCLE); lv_obj_set_style_bg_opa(o, a, 0); return o; }
static uint32_t shade(uint32_t c, int k) { return lv_color_to_u32(lv_color_mix(COL(INK), COL(c), k)) & 0xFFFFFF; }
static lv_obj_t *badge(lv_obj_t *p, int cx, int cy, int d, uint32_t c, const char *icon, const lv_font_t *f) { lv_obj_t *o = dot(p, cx, cy, d, c, 255), *l = txt(o, icon, f, INK); lv_obj_center(l); return o; }
static lv_obj_t *wide(lv_obj_t *p, int x, int y, int w, const char *s, uint32_t c, uint32_t t, lv_event_cb_t cb) { lv_obj_t *b = box(p, x, y, w, 60); bg(b, c, 30); lv_obj_set_style_bg_color(b, COL(shade(c, 50)), LV_STATE_PRESSED); lv_obj_t *l = txt(b, s, fit(F_BODY, true), t); lv_obj_center(l); tap(b, cb, NULL); return b; }
static void set_text(lv_obj_t *l, const char *s) { if (l && strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }
static void size_str(char *b, size_t n, uint64_t v) { if (v < 1000) snprintf(b, n, "%d bytes", (int)v); else if (v < 1000000) snprintf(b, n, "%d KB", (int)((v + 999) / 1000)); else if (v < 1000000000ull) snprintf(b, n, "%.1f MB", v / 1e6); else snprintf(b, n, "%.1f GB", v / 1e9); }
static void count_str(char *b, size_t n, int k) { snprintf(b, n, k == 1 ? "1 file" : "%d files", k); }
static bool online(void) { return W.state == NET_CONNECTED; }

static void wifi_cb(lv_event_t *e) { (void)e; page_open(&PG_WIFI); }
static void again_cb(lv_event_t *e) { (void)e; share_ready(); }
static void files_cb(lv_event_t *e) { (void)e; share_ready(); page_open(&PG_FILES); }
static void videos_cb(lv_event_t *e) { (void)e; share_ready(); page_open(&PG_VIDEOS); }
static void music_cb(lv_event_t *e) { (void)e; share_ready(); page_open(&PG_SONGS); }
static void pick_cb(lv_event_t *e) { if ((int32_t)(plat_ticks() - S.since) < NEW_MS) return; share_answer((intptr_t)lv_event_get_user_data(e)); }        // a tap meant for the page before doesn't count
static void stop_ok(bool ok, void *u) { (void)u; if (ok) share_stop(); }
static void ask_stop(void) { if (stop_q) return; stop_q = dialog(IC_WARNING_CIRCLE, T.danger, "Stop receiving?", "Files that have arrived completely stay. The rest isn't saved.", "Stop", "Go on", stop_ok, NULL); lv_obj_null_on_delete(&stop_q); }
static void stop_cb(lv_event_t *e) { (void)e; ask_stop(); }

static void b_ready(lv_obj_t *f)
{
    lv_obj_t *c = box(f, 0, 0, MW, 262); bg(c, BLU, 36); lv_obj_set_style_clip_corner(c, true, 0); if (page_entering) enter_up(c, 0);
    dot(c, 150, 131, 330, 0xFFFFFF, 46); dot(c, 696, 236, 92, COR, 255); dot(c, 636, 24, 30, AMB, 255);
    for (int i = 0; i < 2; i++) { wave[i] = dot(c, 150, 131, 140, 0xFFFFFF, 0); }
    dot(c, 150, 131, 214, 0xFFFFFF, 70); badge(c, 150, 131, 122, CRM, IC_LAPTOP, &ic56);
    lab(c, 316, 42, 400, "Ready to receive", fit(F_HEAD, true), INK);
    lv_obj_t *l = txt(c, "Open handsDeveloper on your PC and choose Share. Your PC has to be on the same Wi-Fi.", fit(F_BODY, false), INK); lv_obj_set_pos(l, 316, 88); lv_obj_set_width(l, 340);
    char n[32], s[64]; plat_share_name(n, sizeof n); l = box(c, 316, 192, LV_SIZE_CONTENT, 44); bg(l, INK, 22); lv_obj_set_style_pad_hor(l, 20, 0); l = txt(l, n, fit(F_BODY, true), 0xFFFFFF); lv_obj_set_align(l, LV_ALIGN_LEFT_MID);
    const struct { const char *i, *a; uint32_t c; } R[2] = { { IC_GLOBE_HEMISPHERE_WEST, "Address, if the PC can't find it", AMB }, { IC_FOLDER, "New files go to the folder", GRN } };
    for (int i = 0; i < 2; i++) { lv_obj_t *o = box(f, i * 378, 278, 366, 88); bg(o, T.row, 28); if (page_entering) enter_up(o, i + 1); badge(o, 48, 44, 56, R[i].c, R[i].i, &ic24); snprintf(s, sizeof s, "%s", i ? SH_DIR : W.ip); lab(o, 92, 16, 262, R[i].a, fit(F_CAP, false), T.text2); lab(o, 92, 42, 262, s, fit(F_BODY, true), T.text); }
}
static void b_offline(lv_obj_t *f)
{
    lv_obj_t *c = box(f, 0, 0, MW, MH); bg(c, T.row, 36); badge(c, MW / 2, 92, 104, AMB, IC_WIFI_SLASH, &ic56);
    lv_obj_t *l = txt(c, "Wi-Fi first", fit(F_HEAD, true), T.text); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 162); l = txt(c, "Files come over the Wi-Fi that your PC uses too.", fit(F_BODY, false), T.text2); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 208);
    wide(c, MW / 2 - 130, 272, 260, "Open Wi-Fi", AMB, INK, wifi_cb);
}
static void b_ask(lv_obj_t *f)
{
    char s[128], a[24], b[24]; badge(f, 38, 38, 76, BLU, IC_LAPTOP, &ic32); count_str(a, sizeof a, S.n); size_str(b, sizeof b, S.total);
    lab(f, 94, 6, 640, S.pc, fit(F_SUB, true), T.text); snprintf(s, sizeof s, "wants to send %s, %s", a, b); lab(f, 94, 42, 640, s, fit(F_BODY, false), T.text2);
    lv_obj_t *c = box(f, 0, 92, MW, 108); bg(c, T.row, 28); int k = LV_MIN(S.n, SH_SHOW), more = S.n - 3;
    if (S.n <= SH_SHOW) for (int i = 0; i < k; i++) lab(c, 24 + i % 2 * 356, k <= 2 ? 38 : 18 + i / 2 * 42, k == 1 ? 690 : 334, S.name[i], fit(F_BODY, false), T.text);
    else { for (int i = 0; i < 3; i++) lab(c, 24 + i % 2 * 356, 18 + i / 2 * 42, 334, S.name[i], fit(F_BODY, false), T.text); snprintf(s, sizeof s, "and %d more", more); lab(c, 380, 60, 334, s, fit(F_BODY, true), T.text2); }
    for (int i = 0; i < 2; i++) {
        int v = i ? VOL_BOARD : VOL_CARD; vol_t o; plat_vol_get(v, &o); bool room = !o.measured || o.free >= share_need(v, S.total, S.n), ok = o.ready && o.writable && room; uint32_t col = i ? CRM : AMB, t = ok ? INK : T.text2;
        lv_obj_t *q = box(f, i * 290, 216, 278, 150); bg(q, ok ? col : T.row, 32); lv_obj_set_style_clip_corner(q, true, 0); if (ok) { dot(q, 238, 30, 130, 0xFFFFFF, 70); lv_obj_set_style_bg_color(q, COL(shade(col, 50)), LV_STATE_PRESSED); tap(q, pick_cb, (void *)(intptr_t)v); }
        lv_obj_t *l = txt(q, i ? IC_CPU : IC_SIM_CARD, &ic32, t); lv_obj_set_pos(l, 22, 18); lab(q, 22, 72, 240, i ? "Board" : "Memory card", fit(F_SUB, true), t);
        size_str(a, sizeof a, o.free); if (!o.ready || !o.writable) strcpy(s, i ? "Not available" : "No card in the slot"); else if (!room) strcpy(s, "Not enough room"); else if (o.measured) snprintf(s, sizeof s, "%s free", a); else strcpy(s, "Save it here"); lab(q, 22, 108, 240, s, fit(F_CAP, false), t);
    }
    lv_obj_t *q = box(f, 580, 216, 164, 150); bg(q, T.row, 32); lv_obj_set_style_bg_color(q, COL(T.row_press), LV_STATE_PRESSED); tap(q, pick_cb, (void *)(intptr_t)-1); lv_obj_t *l = txt(q, IC_X, &ic32, COR); lv_obj_set_pos(l, 22, 18); lab(q, 22, 72, 130, "No", fit(F_SUB, true), T.text); lab(q, 22, 108, 130, "Don't save", fit(F_CAP, false), T.text2);
}
static void vals(void)
{
    if (!bar_) return;
    char s[96], a[24], b[24]; int p = S.total ? (int)(S.got * 1000 / S.total) : 1000; lv_obj_set_width(bar_, LV_MAX(20, (MW - 64) * p / 1000)); snprintf(s, sizeof s, "%d%%", p / 10); set_text(pct_, s); set_text(what_, S.now);
    size_str(a, sizeof a, S.got); size_str(b, sizeof b, S.total); snprintf(s, sizeof s, "%s of %s", a, b); if (S.n > 1) snprintf(s + strlen(s), sizeof s - strlen(s), "   %d of %d files", S.at + 1, S.n); set_text(how_, s);
    uint32_t t = plat_ticks(); if (!sp_at || S.got < sp_got) { sp_at = t; sp_got = S.got; speed = 0; } else if (t - sp_at >= 1000) { float v = (S.got - sp_got) * 1000.f / (t - sp_at); speed = speed ? speed * .6f + v * .4f : v; sp_at = t; sp_got = S.got; }
    if (speed > 2000) { int r = (S.total - S.got) / speed; size_str(a, sizeof a, (uint64_t)speed); if (r >= 90) snprintf(s, sizeof s, "%s a second, %d min left", a, (r + 30) / 60); else snprintf(s, sizeof s, "%s a second, %d s left", a, LV_MAX(r, 1)); set_text(left_, s); }
}
static void b_get(lv_obj_t *f)
{
    lv_obj_t *c = box(f, 0, 0, MW, 290); bg(c, T.row, 36); badge(c, 82, 78, 100, AMB, IC_DOWNLOAD_SIMPLE, &ic56); char s[80]; snprintf(s, sizeof s, "From %s to the %s", S.pc, S.vol == VOL_CARD ? "memory card" : "board");
    what_ = lab(c, 156, 38, 440, S.now, fit(F_SUB, true), T.text); lab(c, 156, 78, 440, s, fit(F_BODY, false), T.text2); pct_ = txt(c, "0%", fit(F_BIG, true), T.text); lv_obj_align(pct_, LV_ALIGN_TOP_RIGHT, -32, 46);
    lv_obj_t *t = box(c, 32, 168, MW - 64, 20); bg(t, T.row_press, 10); bar_ = box(t, 0, 0, 20, 20); bg(bar_, AMB, 10);
    how_ = lab(c, 32, 208, 400, "", fit(F_BODY, false), T.text); left_ = txt(c, "", fit(F_BODY, false), T.text2); lv_obj_align(left_, LV_ALIGN_TOP_RIGHT, -32, 208); lab(c, 32, 246, 680, "Leave the board on and the memory card in.", fit(F_CAP, false), T.text2);
    wide(f, 0, 306, MW, "Stop", T.row, T.text, stop_cb); vals();
}
static void b_end(lv_obj_t *f)
{
    bool ok = S.state == SH_DONE && S.saved; char s[140], a[24]; count_str(a, sizeof a, S.saved); uint32_t c = ok ? 0x3CC47C : COR; lv_obj_t *q = box(f, 0, 0, MW, 290); bg(q, c, 36); lv_obj_set_style_clip_corner(q, true, 0);
    dot(q, 150, 145, 330, 0xFFFFFF, 52); dot(q, 150, 145, 214, 0xFFFFFF, 70); badge(q, 150, 145, 122, CRM, ok ? IC_CHECK_CIRCLE : IC_WARNING_CIRCLE, &ic56); dot(q, 700, 268, 84, INK, 255);
    if (ok) snprintf(s, sizeof s, "%s saved", a); else strcpy(s, !strncmp(S.msg, "You stopped", 11) ? "Stopped" : "It didn't work"); lab(q, 316, 62, 400, s, fit(F_HEAD, true), INK);
    if (ok) snprintf(s, sizeof s, "On the %s, in the folder " SH_DIR ".%s%s", S.vol == VOL_CARD ? "memory card" : "board", S.msg[0] ? " " : S.vids ? S.songs ? " Songs and videos have their own apps too." : " Watch them in Videos." : S.songs ? " Songs are in Music too." : "", S.msg);
    else if (S.saved) snprintf(s, sizeof s, "%s %s saved before that.", S.msg, S.saved == 1 ? "1 file was" : a); 
    else snprintf(s, sizeof s, "%s", S.msg);
    if (!ok && S.saved > 1) snprintf(s, sizeof s, "%s %s were saved before that.", S.msg, a);
    lv_obj_t *l = txt(q, s, fit(F_BODY, false), INK); lv_obj_set_pos(l, 316, 112); lv_obj_set_width(l, 360);
    if (!S.saved) { wide(f, 0, 306, MW, "Okay", T.row, T.text, again_cb); return; }
    bool two = S.songs || S.vids; int w = two ? 240 : 366, x = 0; if (two) { wide(f, 0, 306, w, S.vids ? "Watch" : "Play songs", AMB, INK, S.vids ? videos_cb : music_cb); x = 252; } wide(f, x, 306, w, "Open Files", two ? CRM : AMB, INK, files_cb); wide(f, x + w + 12, 306, w, "Done", T.row, T.text, again_cb);
}
static void gone_cb(lv_event_t *e) { (void)e; wave[0] = wave[1] = bar_ = pct_ = what_ = how_ = left_ = NULL; }
static uint8_t kind(void) { return !online() && S.state <= SH_READY ? 0 : LV_MAX(S.state, SH_READY); }
static void b_share(lv_obj_t *b)
{
    lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_style_pad_all(b, 0, 0); lv_obj_t *f = box(b, 0, 0, MW, MH); lv_obj_add_event_cb(f, gone_cb, LV_EVENT_DELETE, NULL);
    plat_wifi_get(&W); share_get(&S); rev_ = S.rev; net_ = W.state; drawn = kind();
    switch (drawn) { case 0: b_offline(f); break; case SH_ASK: b_ask(f); break; case SH_GET: b_get(f); break; case SH_DONE: case SH_FAIL: b_end(f); break; default: b_ready(f); }
}
static void t_share(void)
{
    static int n; plat_wifi_get(&W); share_get(&S); if (kind() != drawn || (drawn <= SH_READY && W.state != net_)) { sp_at = 0; page_swap(0, true); return; }
    if (S.rev != rev_) { rev_ = S.rev; if (drawn == SH_GET) vals(); }
    if (wave[0] && !cfg.reduce_motion) { n = (n + 1) % 1000; for (int i = 0; i < 2; i++) { float t = (lv_tick_get() % 2600) / 2600.f + i * .5f; if (t >= 1) t -= 1; int d = 130 + 230 * t; lv_obj_set_size(wave[i], d, d); lv_obj_set_pos(wave[i], 150 - d / 2, 131 - d / 2); lv_obj_set_style_bg_opa(wave[i], (int)(90 * (1 - t)), 0); } }
}
static bool u_share(void) { if (S.state != SH_GET) return false; ask_stop(); return true; }
const page_t PG_SHARE = { .title = "Share", .build = b_share, .tick = t_share, .up = u_share };

/* wherever you are: open while the page is in front (a Files page over it closes the door), and awake while something arrives */
void share_tick(void)
{
    if (!page_top(&PG_SHARE)) { if (share_is_open()) { share_t s; share_get(&s); if (s.state != SH_GET) share_close(); } if (!share_is_open()) return; }
    else if (!share_is_open()) { static wifi_info_t w; plat_wifi_get(&w); if (w.state != NET_CONNECTED) return; char n[32]; plat_share_name(n, sizeof n); share_open(n); }
    share_t s; if (share_rev() == seen) return;
    seen = share_rev(); share_get(&s); static uint8_t was; if (s.state == SH_GET || (s.state == SH_ASK && was != SH_ASK)) { if (s.state == SH_ASK) ui_wake(); lv_display_trigger_activity(NULL); }
    if (s.state != SH_GET && stop_q) lv_obj_delete(stop_q);          // it's over already
    if (s.state != was) { if (s.state == SH_ASK) chime_ring(0); if (s.state == SH_DONE) chime_ring(2); was = s.state; }
}
