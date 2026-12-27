// Agents: what the AI agents on the PC are doing, and the page where a request is read and answered.
// Rules of the request page: nothing is approved before its end has been seen, risky things need a long press, and a request that just appeared can't be hit by accident.
#include "ui.h"
#include "../agents/agents.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
LV_FONT_DECLARE(code_18) LV_FONT_DECLARE(code_22)
#define MX 28
#define MW 744
#define MH 366
#define HOLD_MS 1100
#define NEW_MS 700
#define GREEN 0x2FA866
#define AMBER 0xE99A1C
#define RED 0xE5484D

static ag_t A; static char body[AG_BODY + 1]; static uint32_t rev_;
static void one_line(lv_obj_t *l, int w, const lv_font_t *f) { lv_obj_set_width(l, w); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(f)); }
static const lv_font_t *fit(int step, bool semi) { return fnt(LV_MIN(step, step + 1 - cfg.text_size), semi); }        // these pages have fixed places: very large text stops growing here
static void set_text(lv_obj_t *l, const char *s) { if (l && strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }
static uint32_t agent_col(const char *n) { return strstr(n, "Claude") ? 0xD9744F : strstr(n, "Copilot") ? 0x5B7CFA : strstr(n, "Codex") ? 0x2F9C8D : 0x7D8AA5; }
static const struct { const char *w; uint32_t c; } ST[] = { { "Working", 0x3B82F6 }, { "Needs you", AMBER }, { "Finished", GREEN } };
static const struct { const char *w, *icon; uint32_t c; } RK[] = { { "Only looks", IC_EYE, GREEN }, { "Changes things", IC_PENCIL_SIMPLE, AMBER }, { "Careful", IC_SHIELD_WARNING, RED } };
static const char *const HOW[] = { "Approved", "Refused", "On the PC", "No answer", "Stopped asking" };
static void ago(char *b, size_t n, uint32_t since) { int s = (int32_t)(ag_ms() - since) / 1000; if (s < 0) s = 0; if (s < 5) snprintf(b, n, "now"); else if (s < 60) snprintf(b, n, "%d s", s); else if (s < 3600) snprintf(b, n, "%d min", s / 60); else snprintf(b, n, "%d h", s / 3600); }
static lv_obj_t *tile(lv_obj_t *p, const char *agent, int s, const lv_font_t *f) { lv_obj_t *q = box(p, 0, 0, s, s); bg(q, agent_col(agent), s * 28 / 100); lv_obj_t *i = txt(q, IC_TERMINAL_WINDOW, f, 0xFFFFFF); lv_obj_center(i); return q; }
static lv_obj_t *chip(lv_obj_t *p, const char *icon, const char *s, uint32_t c)
{
    lv_obj_t *o = box(p, 0, 0, LV_SIZE_CONTENT, 32); bg(o, c, 16); lv_obj_set_style_bg_opa(o, T.night ? 60 : 38, 0); lv_obj_set_style_pad_hor(o, 12, 0); lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW); lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); lv_obj_set_style_pad_column(o, 6, 0);
    lv_color_t k = lv_color_mix(T.night ? lv_color_white() : lv_color_black(), COL(c), 90);
    lv_obj_t *l; if (icon) { l = txt(o, icon, &ic18, 0); lv_obj_set_style_text_color(l, k, 0); } l = txt(o, s, fit(F_CAP, true), 0); lv_obj_set_style_text_color(l, k, 0); return o;
}

/* ============================================================ all agents */
static lv_obj_t *when_[AG_SES], *dot[AG_SES];
static void log_cb(lv_event_t *e) { (void)e; page_open(&PG_AGENT_LOG); }
static void req_cb(lv_event_t *e) { (void)e; if (A.req.ready) page_open(&PG_AGENT_REQ); }
static void step(lv_obj_t *p, int i, const char *icon, const char *a, const char *b)
{
    lv_obj_t *c = box(p, i * 252, 0, 240, 206); bg(c, T.row, 24); if (page_entering) enter_up(c, i);
    lv_obj_t *q = box(c, 18, 18, 54, 54); bg(q, T.accent, 16); lv_obj_t *l = txt(q, icon, &ic32, T.on_accent); lv_obj_center(l);
    l = txt(c, a, fit(F_BODY, true), T.text); lv_obj_set_pos(l, 18, 88); lv_obj_set_width(l, 206); l = txt(c, b, fit(F_CAP, false), T.text2); lv_obj_set_width(l, 206); lv_obj_set_pos(l, 18, 88 + lv_font_get_line_height(fit(F_BODY, true)) + 6);
}
static void b_agents(lv_obj_t *b)
{
    ag_get(&A); rev_ = A.rev; char s[96];
    for (int i = 0; i < AG_SES; i++) when_[i] = dot[i] = NULL;
    lv_obj_t *h = box(b, 0, 0, MW, 52); lv_obj_t *d = box(h, 6, 20, 12, 12); bg(d, A.linked ? GREEN : T.text2, 6);
    if (A.linked) snprintf(s, sizeof s, "Connected to %s", A.pc); else snprintf(s, sizeof s, "Not connected to a PC");
    lv_obj_t *l = txt(h, s, fnt(F_BODY, false), T.text2); one_line(l, 480, fnt(F_BODY, false)); lv_obj_align(l, LV_ALIGN_LEFT_MID, 28, 0);
    lv_obj_t *k = box(h, 0, 0, LV_SIZE_CONTENT, 48); lv_obj_set_align(k, LV_ALIGN_RIGHT_MID); bg(k, T.row, 24); lv_obj_set_style_bg_color(k, COL(T.row_press), LV_STATE_PRESSED); lv_obj_set_style_pad_hor(k, 18, 0); lv_obj_set_flex_flow(k, LV_FLEX_FLOW_ROW); lv_obj_set_flex_align(k, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER); lv_obj_set_style_pad_column(k, 8, 0);
    txt(k, IC_CLOCK_COUNTER_CLOCKWISE, &ic24, T.accent); txt(k, "History", fnt(F_BODY, true), T.text); tap(k, log_cb, NULL);
    if (!A.linked) {
        lv_obj_t *w = box(b, 0, 0, MW, 206);
        step(w, 0, IC_PLUG, "Plug it in", "Use the USB cable that goes to your PC."); step(w, 1, IC_DESKTOP, "Start the helper", "Open \"hands Agents\" on the PC."); step(w, 2, IC_TERMINAL_WINDOW, "Use your agent", "Its requests show up here by themselves.");
        l = txt(b, "Everything stays on the cable. Nothing goes over Wi-Fi.", fnt(F_CAP, false), T.text2); lv_obj_set_style_pad_top(l, 8, 0); return;
    }
    if (A.req.ready) {
        const ag_req_t *r = &A.req; lv_obj_t *c = box(b, 0, 0, MW, 84); bg(c, AMBER, 24); lv_obj_set_style_bg_color(c, lv_color_mix(lv_color_black(), COL(AMBER), 40), LV_STATE_PRESSED); tap(c, req_cb, NULL);
        l = txt(c, IC_HAND_PALM, &ic32, 0x1E1402); lv_obj_align(l, LV_ALIGN_LEFT_MID, 22, 0); snprintf(s, sizeof s, "%s in %s", r->agent, r->project);
        lv_obj_t *q = box(c, 72, 0, 520, LV_SIZE_CONTENT); lv_obj_set_flex_flow(q, LV_FLEX_FLOW_COLUMN); l = txt(q, r->title, fit(F_BODY, true), 0x1E1402); one_line(l, 520, fit(F_BODY, true)); l = txt(q, s, fit(F_CAP, false), 0x1E1402); one_line(l, 520, fit(F_CAP, false)); lv_obj_set_align(q, LV_ALIGN_LEFT_MID);
        l = txt(c, "Look", fit(F_BODY, true), 0x1E1402); lv_obj_align(l, LV_ALIGN_RIGHT_MID, -52, 0); l = txt(c, IC_CARET_RIGHT, &ic24, 0x1E1402); lv_obj_align(l, LV_ALIGN_RIGHT_MID, -20, 0);
    }
    if (!A.nses) {
        lv_obj_t *c = box(b, 0, 0, MW, 190); bg(c, T.row, 24); l = txt(c, IC_TERMINAL_WINDOW, &ic56, T.text2); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 26);
        l = txt(c, "No agent is running", fnt(F_BODY, true), T.text); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 96); l = txt(c, "Give Copilot or Claude Code something to do and it appears here.", fit(F_CAP, false), T.text2); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 130); return;
    }
    lv_obj_t *g = box(b, 0, 0, MW, LV_SIZE_CONTENT); lv_obj_set_flex_flow(g, LV_FLEX_FLOW_ROW_WRAP); lv_obj_set_style_pad_column(g, 12, 0); lv_obj_set_style_pad_row(g, 12, 0);
    for (int n = 0, st = 0; st < 3; st++) for (int i = 0; i < A.nses; i++) {                // the ones that need something come first
        const ag_ses_t *q = A.ses + i; int o = q->state == AS_WAITING ? 0 : q->state == AS_WORKING ? 1 : 2; if (o != st) continue;
        lv_obj_t *c = box(g, 0, 0, 366, 128); bg(c, T.row, 24); if (page_entering) enter_up(c, n); n++;
        lv_obj_t *t = tile(c, q->agent, 46, &ic24); lv_obj_set_pos(t, 16, 16);
        l = txt(c, q->project, fit(F_BODY, true), T.text); one_line(l, 150, fit(F_BODY, true)); lv_obj_set_pos(l, 74, 14); l = txt(c, q->agent, fit(F_CAP, false), T.text2); one_line(l, 150, fit(F_CAP, false)); lv_obj_set_pos(l, 74, 16 + lv_font_get_line_height(fit(F_BODY, true)));
        t = chip(c, NULL, ST[q->state].w, ST[q->state].c); lv_obj_align(t, LV_ALIGN_TOP_RIGHT, -14, 16);
        if (q->state == AS_WORKING) { dot[i] = box(t, 0, 0, 8, 8); bg(dot[i], ST[0].c, 4); lv_obj_move_to_index(dot[i], 0); }
        l = txt(c, q->line, fit(F_CAP, false), T.text2); one_line(l, 260, fit(F_CAP, false)); lv_obj_align(l, LV_ALIGN_BOTTOM_LEFT, 18, -16);
        ago(s, sizeof s, q->since); when_[i] = txt(c, s, fit(F_CAP, false), T.text2); lv_obj_align(when_[i], LV_ALIGN_BOTTOM_RIGHT, -18, -16);
    }
}
static void t_agents(void)
{
    if (ag_rev() != rev_) { page_rebuild(); return; }
    static int n; if (++n % 4 == 0) for (int i = 0; i < A.nses; i++) { char s[16]; if (when_[i]) { ago(s, sizeof s, A.ses[i].since); set_text(when_[i], s); } if (dot[i] && !cfg.reduce_motion) lv_obj_set_style_bg_opa(dot[i], n / 4 & 1 ? 90 : 255, 0); }
}

/* =========================================================== one request */
static struct { char id[12]; uint32_t born; bool seen, sent, over; int how; uint32_t left_at; lv_obj_t *code, *yes, *yesl, *fill, *time, *no, *pc; } Q;
static void answer(char a)
{
    if (Q.sent || Q.over || lv_tick_elaps(Q.born) < NEW_MS) return;
    if (a == 'y' && (!Q.seen || A.req.cut)) return;
    if (!ag_answer(Q.id, a)) { toast(IC_INFO, T.accent, "This request is already over"); return; }
    Q.sent = true; lv_obj_t *o[] = { Q.yes, Q.no, Q.pc }; for (int i = 0; i < 3; i++) if (o[i]) lv_obj_add_state(o[i], LV_STATE_DISABLED);
    set_text(a == 'y' ? Q.yesl : a == 'n' ? lv_obj_get_child(Q.no, 0) : lv_obj_get_child(Q.pc, 0), "Sending");
}
static void no_cb(lv_event_t *e) { (void)e; answer('n'); }
static void pc_cb(lv_event_t *e) { (void)e; answer('p'); }
static void a_fill(void *o, int32_t v) { lv_obj_set_width(o, v); }
static void held(lv_anim_t *a) { (void)a; answer('y'); }
static void yes_cb(lv_event_t *e)
{
    lv_event_code_t c = lv_event_get_code(e); bool risky = A.req.risk == AR_RISKY;
    if (!Q.seen || Q.sent) { if (c == LV_EVENT_CLICKED && !Q.sent) { lv_obj_scroll_by_bounded(Q.code, 0, -160, LV_ANIM_ON); } return; }
    if (!risky) { if (c == LV_EVENT_CLICKED) answer('y'); return; }
    if (c == LV_EVENT_PRESSED && lv_tick_elaps(Q.born) >= NEW_MS) { lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, Q.fill); lv_anim_set_exec_cb(&a, a_fill); lv_anim_set_values(&a, 0, lv_obj_get_width(Q.yes)); lv_anim_set_duration(&a, HOLD_MS); lv_anim_set_completed_cb(&a, held); lv_anim_start(&a); }        // the time is the same with less motion chosen
    if (c == LV_EVENT_RELEASED || c == LV_EVENT_PRESS_LOST) { lv_anim_delete(Q.fill, a_fill); if (!Q.sent) lv_obj_set_width(Q.fill, 0); }
}
static void yes_word(void) { if (Q.sent || !Q.yesl) return; bool on = Q.seen; set_text(Q.yesl, !on ? "Scroll to read all" : A.req.risk == AR_RISKY ? "Hold to approve" : "Approve"); lv_obj_set_style_bg_color(Q.yes, COL(!on ? T.row : A.req.risk == AR_RISKY ? 0xB4282D : GREEN), 0); lv_obj_set_style_text_color(Q.yesl, COL(on ? 0xFFFFFF : T.text), 0); }
static void look(void) { if (Q.seen || !Q.code) return; if (lv_obj_get_scroll_bottom(Q.code) <= 6) { Q.seen = true; yes_word(); } }
static void scr_cb(lv_event_t *e) { (void)e; look(); }
static void gone_cb(lv_event_t *e) { (void)e; if (Q.fill) lv_anim_delete(Q.fill, a_fill); Q.code = Q.yes = Q.yesl = Q.fill = Q.time = Q.no = Q.pc = NULL; }
static lv_obj_t *button(lv_obj_t *p, int x, int w, const char *s, uint32_t c, uint32_t t) { lv_obj_t *o = box(p, x, MH - 62, w, 62); bg(o, c, 24); lv_obj_set_style_opa(o, 120, LV_STATE_DISABLED); lv_obj_set_style_clip_corner(o, true, 0); lv_obj_t *l = txt(o, s, fit(F_BODY, true), t); lv_obj_center(l); return o; }
static void b_req(lv_obj_t *b)
{
    lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_style_pad_all(b, 0, 0); lv_obj_t *f = box(b, 0, 0, MW, MH), *l; char s[96];
    ag_get(&A); rev_ = A.rev; const ag_req_t *r = &A.req; lv_obj_add_event_cb(f, gone_cb, LV_EVENT_DELETE, NULL);
    if (!r->ready) { Q.over = true; if (!Q.left_at) Q.left_at = lv_tick_get(); l = txt(f, "Nothing is waiting for you", fnt(F_SUB, true), T.text2); lv_obj_center(l); return; }
    if (strcmp(Q.id, r->id)) { memset(&Q, 0, sizeof Q); strcpy(Q.id, r->id); Q.born = lv_tick_get(); }
    Q.over = false; Q.left_at = 0; Q.sent = r->answer != 0; ag_body(r->id, body, sizeof body);
    lv_obj_t *t = tile(f, r->agent, 44, &ic24); lv_obj_set_pos(t, 0, 0); l = txt(f, r->project, fit(F_BODY, true), T.text); one_line(l, 330, fit(F_BODY, true)); lv_obj_set_pos(l, 56, -1); l = txt(f, r->agent, fit(F_CAP, false), T.text2); lv_obj_set_pos(l, 56, lv_font_get_line_height(fit(F_BODY, true)) - 1);
    lv_obj_t *c = chip(f, RK[r->risk].icon, RK[r->risk].w, RK[r->risk].c); lv_obj_align(c, LV_ALIGN_TOP_RIGHT, -74, 6); Q.time = txt(f, "", fit(F_BODY, true), T.text2); lv_obj_align(Q.time, LV_ALIGN_TOP_RIGHT, 0, 9);
    int y = 54; l = txt(f, r->why, fit(F_CAP, false), r->risk == AR_RISKY ? (T.night ? 0xFF8A8D : 0xB4282D) : T.text2); one_line(l, MW, fit(F_CAP, false)); lv_obj_set_y(l, y); y += lv_font_get_line_height(fit(F_CAP, false)) + 8;
    const lv_font_t *cf = cfg.text_size > 1 || (strlen(body) < 90 && !strchr(body, '\n')) ? &code_22 : &code_18;
    lv_obj_t *o = Q.code = box(f, 0, y, MW, MH - 74 - y); bg(o, T.night ? 0x111726 : 0x161B26, 20); lv_obj_set_style_border_width(o, 1, 0); lv_obj_set_style_border_color(o, COL(0x2B3550), 0); lv_obj_set_style_pad_all(o, 18, 0); lv_obj_add_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE); lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLL_ELASTIC); lv_obj_set_scroll_dir(o, LV_DIR_VER); lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_AUTO); lv_obj_set_style_width(o, 5, LV_PART_SCROLLBAR); lv_obj_set_style_radius(o, 3, LV_PART_SCROLLBAR); lv_obj_set_style_bg_color(o, lv_color_white(), LV_PART_SCROLLBAR); lv_obj_set_style_bg_opa(o, 130, LV_PART_SCROLLBAR); lv_obj_set_style_pad_right(o, 6, LV_PART_SCROLLBAR);
    lv_obj_add_event_cb(o, scr_cb, LV_EVENT_SCROLL, NULL); lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_row(o, 2, 0);
    if (!r->diff) { l = txt(o, body, cf, 0xE8EDF7); lv_obj_set_width(l, MW - 44); lv_obj_set_style_text_line_space(l, 5, 0); }
    else for (char *p = body; p && *p; ) { char *e = strchr(p, '\n'); if (e) *e = 0; l = txt(o, *p ? p : " ", cf, *p == '+' ? 0x7FE0A2 : *p == '-' ? 0xFF9A9A : 0x9FB0CC); lv_obj_set_width(l, MW - 44); if (e) *e++ = '\n'; p = e; }
    if (r->cut) { l = txt(o, "It's longer than this. Read it all on the PC.", fit(F_CAP, true), 0xFFC25C); lv_obj_set_width(l, MW - 44); lv_obj_set_style_pad_top(l, 8, 0); }
    Q.no = button(f, 0, 170, "No", T.row, T.text); tap(Q.no, no_cb, NULL); Q.pc = button(f, 182, r->cut ? MW - 182 : 190, r->cut ? "Answer on the PC" : "On the PC", r->cut ? T.accent : T.row, r->cut ? T.on_accent : T.text); tap(Q.pc, pc_cb, NULL);
    if (!r->cut) {
        lv_obj_t *q = Q.yes = button(f, 384, MW - 384, "Approve", GREEN, 0xFFFFFF); lv_obj_add_flag(q, LV_OBJ_FLAG_CLICKABLE); Q.yesl = lv_obj_get_child(q, 0); Q.fill = box(q, 0, 0, 0, 62); bg(Q.fill, 0xFF6B6F, 0); lv_obj_move_to_index(Q.fill, 0); lv_obj_remove_flag(q, LV_OBJ_FLAG_PRESS_LOCK);
        static const lv_event_code_t E[] = { LV_EVENT_PRESSED, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST, LV_EVENT_CLICKED }; for (int i = 0; i < 4; i++) lv_obj_add_event_cb(q, yes_cb, E[i], NULL);
        lv_obj_update_layout(f); if (lv_obj_get_scroll_bottom(o) <= 6) Q.seen = true; yes_word();
    }
    if (Q.sent) { lv_obj_t *z[] = { Q.yes, Q.no, Q.pc }; for (int i = 0; i < 3; i++) if (z[i]) lv_obj_add_state(z[i], LV_STATE_DISABLED); }
    int left = (int32_t)(r->until - ag_ms()) / 1000; snprintf(s, sizeof s, "%d s", LV_MAX(left, 0)); set_text(Q.time, s);
}
static void t_req(void)
{
    if (ag_rev() != rev_) { ag_t n; ag_get(&n); if (strcmp(n.req.id, Q.id) || !n.req.ready) { page_swap(0, n.req.ready); return; } A = n; rev_ = n.rev; }
    if (Q.over) { if (Q.left_at && lv_tick_elaps(Q.left_at) > 900) { Q.left_at = 0; page_back(); } return; }
    char s[16]; int left = (int32_t)(A.req.until - ag_ms()) / 1000; snprintf(s, sizeof s, "%d s", LV_MAX(left, 0)); if (Q.time) { set_text(Q.time, s); lv_obj_set_style_text_color(Q.time, COL(left < 10 ? RED : T.text2), 0); }
}
static const char *n_req(void) { ag_get(&A); return A.req.ready ? A.req.title : "Request"; }
static void c_req(void) { Q.id[0] = 0; }

/* =============================================================== history */
static void b_log(lv_obj_t *b)
{
    static ag_log_t g[AG_LOG]; int n = ag_log(g, AG_LOG); char s[96], w[16]; static const uint32_t HC[] = { GREEN, RED, 0x7D8AA5, AMBER, 0x7D8AA5 };
    if (!n) { lv_obj_t *c = box(b, 0, 0, MW, 180); lv_obj_t *l = txt(c, "Nothing yet", fnt(F_SUB, true), T.text); lv_obj_align(l, LV_ALIGN_CENTER, 0, -14); l = txt(c, "Requests you answer are listed here.", fnt(F_CAP, false), T.text2); lv_obj_align(l, LV_ALIGN_CENTER, 0, 20); return; }
    for (int i = 0; i < n; i++) {
        lv_obj_t *c = box(b, 0, 0, MW, 84); bg(c, T.row, 20); lv_obj_t *t = tile(c, g[i].agent, 46, &ic24); lv_obj_align(t, LV_ALIGN_LEFT_MID, 16, 0);
        snprintf(s, sizeof s, "%s in %s", g[i].title, g[i].project); lv_obj_t *l = txt(c, s, fit(F_BODY, true), T.text); one_line(l, 420, fit(F_BODY, true)); lv_obj_set_pos(l, 76, 14); l = txt(c, g[i].head, &code_18, T.text2); one_line(l, 420, &code_18); lv_obj_set_pos(l, 76, 48);
        t = chip(c, NULL, HOW[g[i].how], HC[g[i].how]); lv_obj_align(t, LV_ALIGN_RIGHT_MID, -84, 0); ago(w, sizeof w, g[i].at); l = txt(c, w, fit(F_CAP, false), T.text2); lv_obj_align(l, LV_ALIGN_RIGHT_MID, -18, 0);
    }
    lv_obj_t *l = txt(b, "The history is forgotten when the board restarts.", fnt(F_CAP, false), T.text2); lv_obj_set_style_pad_top(l, 6, 0);
}
const page_t PG_AGENTS = { .title = "Agents", .build = b_agents, .tick = t_agents }, PG_AGENT_REQ = { .title = "Request", .build = b_req, .tick = t_req, .closed = c_req, .name = n_req }, PG_AGENT_LOG = { .title = "History", .build = b_log };

/* ==================================================== wherever you are */
static lv_obj_t *ban; static char told[12];
static void ban_close(void) { if (ban) { lv_anim_delete(ban, NULL); lv_obj_delete(ban); ban = NULL; } }
static void open_req(void *u) { (void)u; ban_close(); if (!page_top(&PG_AGENT_REQ)) page_open(&PG_AGENT_REQ); }
static void ban_cb(lv_event_t *e) { (void)e; lv_async_call(open_req, NULL); }
static void banner(const ag_req_t *r)
{
    ban_close(); char s[96]; lv_obj_t *o = ban = box(lv_layer_top(), 0, -90, 560, 76); lv_obj_set_align(o, LV_ALIGN_TOP_MID); bg(o, AMBER, 26); tap(o, ban_cb, NULL);
    lv_obj_t *l = txt(o, IC_HAND_PALM, &ic32, 0x1E1402); lv_obj_align(l, LV_ALIGN_LEFT_MID, 20, 0); l = txt(o, r->title, fit(F_BODY, true), 0x1E1402); one_line(l, 390, fit(F_BODY, true)); lv_obj_set_pos(l, 66, 12);
    snprintf(s, sizeof s, "%s in %s", r->agent, r->project); l = txt(o, s, fit(F_CAP, false), 0x1E1402); one_line(l, 390, fit(F_CAP, false)); lv_obj_set_pos(l, 66, 42); l = txt(o, "Look", fit(F_BODY, true), 0x1E1402); lv_obj_align(l, LV_ALIGN_RIGHT_MID, -24, 0);
    anim(o, a_y, -90, 46, 420, 0, NULL);
}
void agents_tick(void)
{
    static uint32_t seen; char t[48], s[80]; int how;
    if (ag_ended(t, &how)) {
        ban_close();
        if (how == AE_YES) chime_ring(2);
        if (how != AE_GONE) { snprintf(s, sizeof s, how == AE_YES ? "Approved: %s" : how == AE_NO ? "Refused: %s" : how == AE_PC ? "Answer it on the PC: %s" : "No answer. It waits on the PC: %s", t); toast(how == AE_YES ? IC_CHECK_CIRCLE : IC_INFO, how == AE_YES ? T.ok : how == AE_NO ? T.danger : T.accent, s); }
    }
    if (ag_rev() == seen) return;
    seen = ag_rev(); static ag_t a; ag_get(&a); if (!a.req.ready) { told[0] = 0; ban_close(); return; }
    if (!strcmp(told, a.req.id)) return;
    strcpy(told, a.req.id); chime_ring(a.req.risk == AR_RISKY ? 1 : 0);
    bool slept = ui_asleep(), idle = lv_display_get_inactive_time(NULL) > 3000; ui_wake(); lv_display_trigger_activity(NULL);
    if (page_top(&PG_AGENT_REQ)) return;                  // the page brings it by itself
    if (page_top(&PG_AGENTS) || (!page_any() && !dialog_any() && !kbd_is_open() && !panel_open() && (slept || idle))) page_open(&PG_AGENT_REQ); else banner(&a.req);
}
void agents_home(char *b, size_t n)
{
    static ag_t a; ag_get(&a); int k[3] = { 0 }; for (int i = 0; i < a.nses; i++) k[a.ses[i].state]++;
    if (!a.linked) snprintf(b, n, "Answer your AI agents from the desk.");
    else if (a.req.ready) snprintf(b, n, "%s needs an answer", a.req.agent); else if (k[0]) snprintf(b, n, k[0] == 1 ? "1 agent is working" : "%d agents are working", k[0]); else if (a.nses) snprintf(b, n, "Every agent has finished"); else snprintf(b, n, "Connected to %s. No agent is running.", a.pc);
}
