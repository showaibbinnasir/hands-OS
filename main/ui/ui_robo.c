// RoboStart: pick a part, see on the 3D board where its wires go, then try it. No code needed.
#include "ui.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include <stdlib.h>
#include "../games.h"
#include "../media/media.h"
#include "../robo/robo.h"
#include "../robo/parts.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
LV_FONT_DECLARE(fs_12) LV_FONT_DECLARE(fs_60) LV_FONT_DECLARE(fs_15)
#define AMB 0xFFAE00
#define INK 0x17130B
#define CRM 0xEDE6DB
#define TAU 0xC4BAB3
#define BLU 0x1C9AD6
#define CORAL 0xF2604D
#define USED 0x2563EB
#define OWNC 0x59616F
#define MX 28
#define MW 744
#define MH 366

/* ============================================================ drawings */
static lv_image_dsc_t pics[P_N]; static uint32_t *sheet; static volatile bool sheet_ok, sheet_end; static bool sheet_asked, had;
extern const uint8_t _binary_robo_parts_png_start[], _binary_robo_parts_png_end[];
uint32_t *pic_argb(const uint8_t *f, int len, int *w, int *h);
static void sheet_job(void *u)
{
    (void)u; int w, h; uint32_t *p = pic_argb(_binary_robo_parts_png_start, _binary_robo_parts_png_end - _binary_robo_parts_png_start, &w, &h); if (!p) { sheet_end = true; return; }
    for (int i = 0; i < P_N; i++) pics[i] = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_ARGB8888, .w = PART[i][2], .h = PART[i][3], .stride = w * 4 }, .data_size = w * 4 * PART[i][3], .data = (const uint8_t *)(p + PART[i][1] * w + PART[i][0]) };
    sheet = p; __sync_synchronize(); sheet_ok = sheet_end = true;
}
static bool drawings(void)            // several times a second: gets the drawings, then the 3D board, one after the other. True when the page has to be filled in
{
    static int wait;
    if (!sheet_ok) { if (!sheet_asked) { sheet_asked = true; sheet_end = false; plat_work(sheet_job, NULL); } else if (sheet_end && ++wait > 6) { wait = 0; sheet_asked = false; } }
    if (sheet_end) plat_r3_open(true);
    if (sheet_ok && !had) { had = true; return true; }
    return false;
}
static lv_obj_t *pic(lv_obj_t *p, int i) { lv_obj_t *o = lv_image_create(p); if (sheet_ok) lv_image_set_src(o, &pics[i]); return o; }

/* =============================================================== pieces */
static lv_obj_t *lab(lv_obj_t *p, int x, int y, int w, const char *s, const lv_font_t *f, uint32_t c) { lv_obj_t *l = txt(p, s, f, c); lv_obj_set_pos(l, x, y); if (w) lv_obj_set_width(l, w); return l; }
static lv_obj_t *big(lv_obj_t *p, int x, int y, int w, const char *s, uint32_t c, uint32_t t, lv_event_cb_t cb, void *u)      // a round-ended button
{
    lv_obj_t *b = box(p, x, y, w, 56); bg(b, c, 28); lv_obj_set_style_bg_color(b, lv_color_mix(COL(t), COL(c), 40), LV_STATE_PRESSED);
    lv_obj_t *l = txt(b, s, fnt(LV_MIN(F_BODY, F_BODY + 2 - cfg.text_size), true), t); lv_obj_center(l); tap(b, cb, u); return b;
}
static lv_obj_t *frame(lv_obj_t *b)            // the page's area: nothing scrolls here
{
    lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_style_pad_all(b, 0, 0);
    return box(b, 0, 0, MW, MH);
}
static void chip(lv_obj_t *p, const char *s) { lv_obj_t *o = box(p, 18, 16, LV_SIZE_CONTENT, 34); bg(o, INK, 17); lv_obj_set_style_pad_hor(o, 14, 0); lv_obj_t *l = txt(o, s, fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size), true), 0xFFFFFF); lv_obj_set_align(l, LV_ALIGN_LEFT_MID); }
static void set_text(lv_obj_t *l, const char *s) { if (l && strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }

/* ================================================================= pins */
static const char *const NAME[NPIN] = { "GND", "52", "51", "50", "49", "35", "34", "GND", "31", "30", "29", "3V3", "28", "4", "3", "GND", "2", "SCL", "SDA", "3V3",
    "48", "47", "46", "GND", "32", "GND", "DP", "DM", "25", "24", "GND", "22", "21", "GND", "5", "38", "37", "GND", "5V", "5V" };
static int gpio_of(int p) { const char *s = NAME[p]; return s[0] >= '0' && s[0] <= '9' && s[1] != 'V' ? (s[1] ? (s[0] - '0') * 10 + s[1] - '0' : s[0] - '0') : -1; }
static int pin_of(int g) { for (int i = 0; i < NPIN; i++) if (gpio_of(i) == g) return i; return -1; }
static const char *full(int p) { static char b[4][12]; static int k; k = (k + 1) & 3; if (gpio_of(p) >= 0) snprintf(b[k], 12, "GPIO %s", NAME[p]); else snprintf(b[k], 12, "%s", NAME[p]); return b[k]; }
static int kind(int p)
{
    int g = gpio_of(p); const char *s = NAME[p];
    if (g < 0) return s[0] == 'D' || s[0] == 'S' ? MK_OWN : MK_POWER;
    return g == 34 || g == 35 || g == 37 || g == 38 || g == 24 || g == 25 ? MK_OWN : MK_FREE;
}

/* ============================================================== 3D stage */
static struct {
    lv_obj_t *o, *im, *tags, *tag[NPIN], *call, *lead, *wait, *tog[2]; lv_image_dsc_t d; lv_timer_t *t; r3_t s; bool all, dirty, shown; int calling; uint8_t callst; char callt[32];
    float yaw, tilt, cx, cy, cz, dist, vx, vy, px, py, sx, sy, moved, home_cx, home_cy, home_w, home_h, home_tilt; bool down; uint32_t since; bool fined; void (*tapped)(int);
} G;
static lv_point_precise_t lpt[2];
static void aim(bool all, bool now)
{
    G.all = all;
    r3_t q = G.s;
    if (all) { G.yaw = .36f; G.tilt = .20f; G.cx = 51; G.cy = 37; G.cz = 0; G.dist = r3_fit(&q, 124, 92); }
    else { G.yaw = 0; G.tilt = G.home_tilt; G.cx = G.home_cx; G.cy = G.home_cy; G.cz = 4; G.dist = r3_fit(&q, G.home_w, G.home_h); }
    if (now || cfg.reduce_motion) { G.s.yaw = G.yaw; G.s.tilt = G.tilt; G.s.cx = G.cx; G.s.cy = G.cy; G.s.cz = G.cz; G.s.dist = G.dist; }
    G.vx = G.vy = 0; G.dirty = true;
    for (int i = 0; i < 2; i++) if (G.tog[i]) { bool on = i == all; bg(G.tog[i], on ? AMB : INK, 22); lv_obj_set_style_text_color(lv_obj_get_child(G.tog[i], 0), COL(on ? INK : 0xFFFFFF), 0); }
}
static void tog_cb(lv_event_t *e) { aim((intptr_t)lv_event_get_user_data(e), false); }
static uint32_t mark_col(int k, uint32_t *t) { static const uint32_t C[] = { 0xFFFFFF, OWNC, INK, USED, AMB, CORAL }; *t = k == MK_FREE || k == MK_HINT || k == MK_BAD ? INK : 0xFFFFFF; return C[k]; }
static void place_tags(const r3_t *s)
{
    float ax, ay, bx, by; bool f = r3_spot(s, hole_x(0), 54.37f, 4.5f, &ax, &ay); r3_spot(s, hole_x(19), 54.37f, 4.5f, &bx, &by);
    float pitch = hypotf(bx - ax, by - ay) / 19; bool on = f && cosf(s->yaw) * cosf(s->tilt) > .45f && pitch > 22 && fabsf(by - ay) < s->w * .3f;
    lv_obj_set_flag(G.tags, LV_OBJ_FLAG_HIDDEN, !on);
    if (on) for (int i = 0; i < NPIN; i++) {
        float x, y; r3_spot(s, hole_x(i), i < 20 ? 50.6f : 61.2f, 4.5f, &x, &y); int w = LV_MIN(36, (int)pitch - 2);
        lv_obj_t *o = G.tag[i]; bool in = x > -20 && x < s->w + 20; lv_obj_set_flag(o, LV_OBJ_FLAG_HIDDEN, !in); if (!in) continue;
        lv_obj_set_size(o, w, 18); lv_obj_set_pos(o, lroundf(x) - w / 2, lroundf(y) - 9);
    }
    bool c = G.calling >= 0; float x = 0, y = 0; if (c) c = r3_spot(s, hole_x(G.calling), hole_y(G.calling), 4.6f, &x, &y);
    lv_obj_set_flag(G.call, LV_OBJ_FLAG_HIDDEN, !c); lv_obj_set_flag(G.lead, LV_OBJ_FLAG_HIDDEN, !c);
    if (c) {
        lv_obj_update_layout(G.call); int w = lv_obj_get_width(G.call), X = LV_CLAMP(w / 2 + 10, (int)x + (G.all ? 34 : 50), s->w - w / 2 - 10);
        lv_obj_set_pos(G.call, X - w / 2, 14); lpt[0].x = X; lpt[0].y = 50; lpt[1].x = lroundf(x); lpt[1].y = LV_MAX(50, lroundf(y)); lv_line_set_points_mutable(G.lead, lpt, 2);
    }
}
static void stage_step(lv_timer_t *t)
{
    (void)t; if (!G.o) return;
    r3_t made; const uint16_t *p = plat_r3_take(&made);
    if (p && made.w == G.s.w && made.h == G.s.h) {
        lv_image_cache_drop(&G.d);
        G.d = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = made.w, .h = made.h, .stride = made.w * 2 }, .data_size = made.w * made.h * 2, .data = (const uint8_t *)p };
        lv_image_set_src(G.im, &G.d); lv_obj_invalidate(G.im); place_tags(&made);
        if (G.wait) { lv_obj_delete(G.wait); G.wait = NULL; }
    }
    if (!plat_r3_ready()) { if (plat_r3_failed() && G.wait) { set_text(G.wait, "The 3D board couldn't be opened. Go back to Home and open RoboStart again."); } return; }
    float k = cfg.reduce_motion ? 1 : .22f, far = 0;
    if (!G.down) { G.yaw += G.vx; G.tilt += G.vy; G.vx *= .90f; G.vy *= .90f; if (fabsf(G.vx) < .002f) G.vx = 0; if (fabsf(G.vy) < .002f) G.vy = 0; }
    else if (lv_tick_elaps(G.since) > 80) G.vx = G.vy = 0;
    G.tilt = LV_CLAMP(-1.3f, G.tilt, 1.3f);
    #define GO(v, e) { float d = G.v - G.s.v; if (fabsf(d) > e) { G.s.v += d * k; far = 1; } else if (d != 0) { G.s.v = G.v; far = 1; } }
    GO(yaw, .002f) GO(tilt, .002f) GO(cx, .03f) GO(cy, .03f) GO(cz, .03f) GO(dist, .1f)
    if (far > 0 || G.dirty) { G.s.fine = 0; if (plat_r3_ask(&G.s)) { G.dirty = false; G.fined = false; G.since = lv_tick_get(); } else if (far > 0) G.dirty = true; }
    else if (!G.fined && !G.down) { G.s.fine = 1; if (plat_r3_ask(&G.s)) G.fined = true; }
}
static void stage_touch(lv_event_t *e)
{
    lv_event_code_t c = lv_event_get_code(e); lv_point_t p; lv_indev_get_point(lv_indev_active(), &p);
    if (c == LV_EVENT_PRESSED) { G.down = true; G.px = G.sx = p.x; G.py = G.sy = p.y; G.moved = 0; G.vx = G.vy = 0; return; }
    if (c == LV_EVENT_PRESSING) {
        float dx = p.x - G.px, dy = p.y - G.py; if (dx == 0 && dy == 0) return;
        G.px = p.x; G.py = p.y; G.moved += fabsf(dx) + fabsf(dy); if (G.moved < 9) return;
        float a = -dx * .009f, b = dy * .009f; G.yaw += -a; G.tilt += -b; G.vx = G.vx * .5f - a * .5f; G.vy = G.vy * .5f - b * .5f; G.since = lv_tick_get(); return;
    }
    G.down = false;
    if (c == LV_EVENT_RELEASED && G.moved < 9 && G.tapped) {
        lv_area_t a; lv_obj_get_coords(G.o, &a); int best = -1; float d = 26, x, y;
        for (int i = 0; i < NPIN; i++) { if (!r3_spot(&G.s, hole_x(i), hole_y(i), 4.6f, &x, &y)) break; float q = hypotf(x + a.x1 - p.x, y + a.y1 - p.y); if (q < d) { d = q; best = i; } }
        if (best >= 0) G.tapped(best);
    }
}
static void stage_gone(lv_event_t *e) { (void)e; if (G.t) lv_timer_delete(G.t); G.t = NULL; G.o = NULL; G.wait = NULL; G.tog[0] = G.tog[1] = NULL; G.down = false; }
static void show_marks(void)                   // after G.s.mark, G.calling or G.callt changed
{
    for (int i = 0; i < NPIN; i++) { uint32_t t, c = mark_col(G.s.mark[i], &t); bg(G.tag[i], c, 5); lv_obj_set_style_text_color(lv_obj_get_child(G.tag[i], 0), COL(t), 0); }
    uint32_t t, c = mark_col(G.callst, &t); bg(G.call, c, 19); lv_obj_t *l = lv_obj_get_child(G.call, 0); set_text(l, G.callt); lv_obj_set_style_text_color(l, COL(t), 0); lv_obj_set_style_line_color(G.lead, COL(c), 0);
    G.dirty = true;
}
static void stage(lv_obj_t *p, int x, int y, int w, int h, bool keep)       // keep: the camera stays where the finger left it
{
    static float was[6]; bool same = keep && G.s.w == w && G.s.h == h; if (same) { float q[6] = { G.yaw, G.tilt, G.cx, G.cy, G.cz, G.dist }; memcpy(was, q, sizeof q); }
    bool all = same && G.all;
    G.s.w = w; G.s.h = h; G.s.round = 26; G.s.extra = 1;
    G.s.back = lv_color_to_u16(COL(CRM)); G.s.page = lv_color_to_u16(COL(T.bg));
    lv_obj_t *o = G.o = box(p, x, y, w, h); bg(o, CRM, 26);
    G.im = lv_image_create(o); if (G.d.data && G.d.header.w == w && G.d.header.h == h && plat_r3_ready()) lv_image_set_src(G.im, &G.d);
    else { G.wait = txt(o, "Loading the board", fnt(F_BODY, true), INK); lv_obj_set_width(G.wait, w - 80); lv_obj_set_style_text_align(G.wait, LV_TEXT_ALIGN_CENTER, 0); lv_obj_center(G.wait); }
    G.tags = box(o, 0, 0, w, h); lv_obj_add_flag(G.tags, LV_OBJ_FLAG_HIDDEN);
    for (int i = 0; i < NPIN; i++) { G.tag[i] = box(G.tags, 0, 0, 26, 18); lv_obj_t *l = txt(G.tag[i], NAME[i], &fs_12, INK); if (strlen(NAME[i]) > 2) lv_obj_set_style_text_letter_space(l, -1, 0); lv_obj_center(l); }
    G.lead = lv_line_create(o); lv_obj_set_style_line_width(G.lead, 4, 0); lv_obj_add_flag(G.lead, LV_OBJ_FLAG_HIDDEN);
    G.call = box(o, 0, 14, LV_SIZE_CONTENT, 38); lv_obj_set_style_pad_hor(G.call, 16, 0); lv_obj_t *l = txt(G.call, "", fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true), INK); lv_obj_set_align(l, LV_ALIGN_LEFT_MID); lv_obj_add_flag(G.call, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE); lv_obj_remove_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
    static const lv_event_code_t E[] = { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST };
    for (int i = 0; i < 4; i++) lv_obj_add_event_cb(o, stage_touch, E[i], NULL);
    lv_obj_add_event_cb(o, stage_gone, LV_EVENT_DELETE, NULL);
    /* what the colours mean */
    static const struct { uint32_t c; const char *s; } K[] = { { 0xFFFFFF, "Free" }, { USED, "In use" }, { OWNC, "Board uses it" }, { INK, "Power, GND" } };
    bool wide = w > 600; lv_obj_t *q = box(o, 12, 0, LV_SIZE_CONTENT, LV_SIZE_CONTENT); lv_obj_set_align(q, LV_ALIGN_BOTTOM_LEFT); lv_obj_set_y(q, -12); bg(q, 0xFFFFFF, 16);
    lv_obj_set_style_pad_hor(q, 12, 0); lv_obj_set_style_pad_ver(q, wide ? 12 : 8, 0); lv_obj_set_flex_flow(q, wide ? LV_FLEX_FLOW_ROW : LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_row(q, 3, 0); lv_obj_set_style_pad_column(q, 14, 0);
    for (int i = 0; i < 4; i++) { lv_obj_t *r = box(q, 0, 0, LV_SIZE_CONTENT, 18); lv_obj_t *d = box(r, 0, 2, 14, 14); bg(d, K[i].c, 4); lv_obj_set_style_border_width(d, 1, 0); lv_obj_set_style_border_color(d, COL(INK), 0); lv_obj_t *z = txt(r, K[i].s, &fs_15, INK); lv_obj_set_pos(z, 21, 0); }
    lv_obj_t *v = box(o, 0, 0, LV_SIZE_CONTENT, 44); lv_obj_set_align(v, LV_ALIGN_BOTTOM_RIGHT); lv_obj_set_pos(v, -12, -12); bg(v, INK, 22); lv_obj_set_flex_flow(v, LV_FLEX_FLOW_ROW);
    static const char *const VN[] = { "Pins", "Whole board" };
    for (int i = 0; i < 2; i++) { lv_obj_t *b = G.tog[i] = box(v, 0, 0, LV_SIZE_CONTENT, 44); lv_obj_set_style_pad_hor(b, 15, 0); lv_obj_t *z = txt(b, VN[i], fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size), true), INK); lv_obj_set_align(z, LV_ALIGN_LEFT_MID); tap(b, tog_cb, (void *)(intptr_t)i); }
    aim(all, !same);
    if (same) { G.yaw = was[0]; G.tilt = was[1]; G.cx = was[2]; G.cy = was[3]; G.cz = was[4]; G.dist = was[5]; }
    G.fined = false; G.dirty = true; G.since = lv_tick_get();
    G.t = lv_timer_create(stage_step, 10, NULL);
}

/* ============================================================ the parts */
typedef struct { const char *name, *sub; uint8_t pin, end; uint32_t col; bool io; } step_t;
typedef struct { const char *name, *low, *what, *ask; uint8_t part, pic, n, nneed; float px, py, cx; step_t st[4]; struct { uint8_t pic; const char *a, *b; } need[3]; } comp_t;
static const comp_t C[] = {
    { "LED", "LED", "Connect the LED", "Does your LED light up?", PT_LED, P_L_LED, 2, 3, 68.9f, 71.5f, 68.9f,
        { { "Short leg to GND", "Push it in, then tap Done", 33, 0, 0x2B2620, false }, { "Long leg to GPIO 5", "Through the resistor", 34, 1, 0xE2432F, true } },
        { { P_M_LED, "1 LED", "Any color" }, { P_M_RES, "1 resistor", "220 to 330 ohm, protects the LED" }, { P_M_WIRES, "2 wires", "One red, one black if you can" } } },
    { "Servo", "servo", "Connect the servo", "Does your servo move?", PT_SERVO, P_L_SERVO, 3, 2, 76, 68, 72.9f,
        { { "Brown to GND", "Push it in, then tap Done", 37, 2, 0x7A4A22, false }, { "Orange to GPIO 2", "This wire tells it to move", 16, 0, 0xF08A1D, true }, { "Red to 5V", "Power goes in last", 38, 1, 0xE2432F, false } },
        { { P_M_SERVO, "1 small servo", "Like the SG90. Only one at a time" }, { P_M_WIRES, "3 wires", "Brown or black, red, orange" } } },
    { "Ultrasonic", "ultrasonic sensor", "Connect the ultrasonic", "", PT_SONAR, P_L_SONAR, 4, 3, 72.5f, 68, 71.9f,
        { { "GND to GND", "Push it in, then tap Done", 33, 0, 0x2B2620, false }, { "Trig to GPIO 3", "Sends the sound", 14, 2, 0xF2B705, true }, { "Echo to GPIO 4", "Between the 2 resistors", 13, 1, 0x2F8F5B, true }, { "VCC to 5V", "Power goes in last", 38, 3, 0xE2432F, false } },
        { { P_M_SONAR, "1 distance sensor", "HC-SR04, with 4 pins" }, { P_M_RES, "2 resistors", "1k from Echo to GPIO 4, 2k from GPIO 4 to GND" }, { P_M_WIRES, "4 wires", "Echo gives 5 volts, so don't skip the resistors" } } },
    { "Button", "button", "Connect the button", "", PT_BUTTON, P_L_PUSH, 2, 2, 66.4f, 69, 65.9f,
        { { "Side 1 to GND", "Push it in, then tap Done", 33, 1, 0x2B2620, false }, { "Side 2 to GPIO 21", "Press it to check", 32, 0, 0xF2B705, true } },
        { { P_M_PUSH, "1 push button", "Any kind with 2 or 4 legs" }, { P_M_WIRES, "2 wires", "Any color" } } } };
enum { V_READY, V_WIRE, V_RUN, V_WORKS, V_HELP };
static struct { int c, v, i, bad; uint64_t skip, start; bool fresh; uint32_t rev; uint8_t autop; int off; float val; bool on, move; int mode; float ph; int dir; } R;
static const comp_t *cur(void) { return &C[R.c]; }
static lv_obj_t *l_big, *l_sub, *l_ok, *l_val, *o_a, *o_b, *o_c, *seg_[3]; static lv_timer_t *run_t;
static void go_async(void *u) { (void)u; if (page_top(&PG_ROBO_PART)) page_swap(0, R.fresh); R.fresh = false; }
static void view(int v)
{
    if (R.v == V_RUN && v != V_RUN) plat_part_stop();
    if (R.v == V_WIRE && v != V_WIRE) plat_pins_watch(false);
    R.fresh = v != R.v; R.v = v;
    if (v == V_WIRE) { plat_pins_watch(true); R.rev = 0; R.skip = R.start = 0; R.off = 0; }
    lv_async_call(go_async, NULL);
}
static void restart(void) { R.i = 0; R.bad = -1; R.autop = 0; }
static void back_to_parts(lv_event_t *e) { (void)e; page_back(); }

/* ---- what you need ---- */
static void have_cb(lv_event_t *e) { (void)e; restart(); view(V_WIRE); }
static void v_ready(lv_obj_t *f)
{
    const comp_t *c = cur(); lv_obj_t *a = box(f, 0, 0, 300, MH); bg(a, CRM, 30);
    lv_obj_t *p = pic(a, c->pic); lv_obj_align(p, LV_ALIGN_CENTER, 0, c->part == PT_LED ? -26 : 0);
    if (c->part == PT_LED) { p = pic(a, P_RES); lv_obj_align(p, LV_ALIGN_BOTTOM_MID, 0, -28); }
    const lv_font_t *ft = fnt(F_BODY, true), *fs = fnt(F_CAP, false); int h = c->nneed > 2 ? 78 : 86;
    for (int i = 0; i < c->nneed; i++) {
        lv_obj_t *r = box(f, 324, i * (h + 8), 420, h); bg(r, T.row, 20); if (page_entering) enter_up(r, i);
        p = pic(r, c->need[i].pic); lv_obj_align(p, LV_ALIGN_LEFT_MID, 44 - PART[c->need[i].pic][2] / 2, 0);
        lv_obj_t *t = box(r, 86, 0, 322, LV_SIZE_CONTENT); lv_obj_set_flex_flow(t, LV_FLEX_FLOW_COLUMN); txt(t, c->need[i].a, ft, T.text); lv_obj_t *s = txt(t, c->need[i].b, fs, T.text2); lv_obj_set_width(s, 322); lv_obj_set_align(t, LV_ALIGN_LEFT_MID);
    }
    lv_obj_t *s = txt(f, IC_SHIELD_CHECK, &ic24, T.night ? AMB : 0xB97A00); lv_obj_set_pos(s, 330, MH - 56 - 36); lab(f, 364, MH - 56 - 34, 380, "The pins stay off while you connect.", fs, T.text2);
    big(f, 324, MH - 56, 420, "I have these", AMB, INK, have_cb, NULL);
}
/* ---- connect ---- */
static void place_step(void) { R.i++; R.bad = -1; if (R.i > cur()->n) R.i = cur()->n; view(V_WIRE); }
static void act_cb(lv_event_t *e)
{
    (void)e; if (R.i >= cur()->n) { view(V_RUN); return; }
    if (R.bad >= 0) { R.skip |= 1ull << gpio_of(R.bad); R.bad = -1; view(V_WIRE); return; }          // looked at and still "wrong": trust the person
    place_step();
}
static void move_word(char *b, size_t n, int a, int t)
{
    int x = t % 20 - a % 20, y = t / 20 - a / 20; char p[40] = "";
    if (x) snprintf(p, sizeof p, "%d hole%s %s", abs(x), abs(x) == 1 ? "" : "s", x > 0 ? "right" : "left");
    snprintf(b, n, "This is %s. Move it %s%s%s.", full(a), p, x && y ? ", " : "", y ? (x ? (y > 0 ? "down" : "up") : y > 0 ? "1 hole down" : "1 hole up") : "");
}
static void v_wire(lv_obj_t *f)
{
    const comp_t *c = cur(); bool all = R.i >= c->n; int h = LV_MIN(86, (MH - 56 - 10 - (c->n - 1) * 8) / c->n); char b[90];
    for (int i = 0; i < c->n; i++) {
        const step_t *s = &c->st[i]; bool ok = i < R.i, now = i == R.i, bad = now && R.bad >= 0; uint32_t bk = bad ? CORAL : now ? AMB : T.row, t1 = now ? INK : ok ? T.text : T.text2, t2 = now ? INK : T.text2;
        lv_obj_t *r = box(f, 0, i * (h + 8), 236, h); bg(r, bk, 20); if (page_entering) enter_up(r, i);
        lv_obj_t *d = box(r, 12, 0, 30, 30); lv_obj_set_align(d, LV_ALIGN_LEFT_MID); bg(d, ok ? T.accent : now ? INK : T.line, 15); snprintf(b, sizeof b, "%d", i + 1);
        lv_obj_t *l = txt(d, ok ? IC_CHECK : b, ok ? &ic18 : fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size), true), ok ? T.on_accent : now ? 0xFFFFFF : T.text2); lv_obj_center(l);
        const char *sub = s->sub; if (ok) sub = R.autop >> i & 1 ? "Found by the board" : "Done"; if (bad) { move_word(b, sizeof b, R.bad, s->pin); sub = b; } else if (now && s->io && c->n < 4) { snprintf(b, sizeof b, "%s", s->sub); }
        lv_obj_t *q = box(r, 52, 0, 178, LV_SIZE_CONTENT); lv_obj_set_flex_flow(q, LV_FLEX_FLOW_COLUMN); int k = LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size) - 1 + (cfg.text_size == 0);
        l = txt(q, s->name, fnt(k, true), t1); lv_obj_set_width(l, 178); l = txt(q, sub, fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size) - 1 + (cfg.text_size == 0), false), t2); lv_obj_set_width(l, 178); lv_obj_set_align(q, LV_ALIGN_LEFT_MID);
    }
    bool io = !all && c->st[R.i].io, bad = R.bad >= 0;
    big(f, 0, MH - 56, 236, all ? "Start" : bad ? "Check again" : io ? "It's in already" : "Done", !all && io && !bad ? T.row : AMB, !all && io && !bad ? T.text : INK, act_cb, NULL);
    G.home_cx = c->cx; G.home_cy = 62.5f; G.home_w = 39.8f; G.home_h = 33; G.home_tilt = .5f; G.tapped = NULL;
    G.s.part = c->part; G.s.px = c->px; G.s.py = c->py; G.s.nwire = c->n;
    for (int i = 0; i < NPIN; i++) G.s.mark[i] = kind(i);
    for (int i = 0; i < c->n; i++) {
        const step_t *s = &c->st[i]; bool in = i < R.i, b_ = i == R.i && bad; if (in) G.s.mark[s->pin] = MK_USED;
        G.s.wire[i] = (wire_t){ b_ ? R.bad : s->pin, s->end, in || b_ ? WR_IN : i == R.i ? WR_NEAR : WR_OFF, s->col };
    }
    if (!all) G.s.mark[c->st[R.i].pin] = MK_HINT;
    if (bad) G.s.mark[R.bad] = MK_BAD;
    G.calling = all ? -1 : bad ? R.bad : c->st[R.i].pin; G.callst = bad ? MK_BAD : MK_HINT;
    if (!all) snprintf(G.callt, sizeof G.callt, bad ? "%s, wrong hole" : "%s here", full(G.calling));
    stage(f, 250, 0, MW - 250, MH, !page_entering); show_marks();
}
static void wire_tick(void)
{
    uint32_t rev; uint64_t u = plat_pins_used(&rev); const comp_t *c = cur(); if (!rev || rev == R.rev) return;
    if (!R.rev) R.start = 0;
    R.rev = rev;
    uint64_t mine = 0; for (int i = 0; i < R.i && i < c->n; i++) if (c->st[i].io) mine |= 1ull << gpio_of(c->st[i].pin);
    /* a wire the board had found is gone again: go back to its step */
    for (int i = 0; i < R.i && i < c->n; i++) if (R.autop >> i & 1 && !(u >> gpio_of(c->st[i].pin) & 1)) { R.i = i; R.autop &= (1 << i) - 1; R.bad = -1; view(V_WIRE); return; }
    uint64_t other = u & ~mine & ~R.skip; if (R.i >= c->n) return;
    const step_t *s = &c->st[R.i]; int g = s->io ? gpio_of(s->pin) : -1;
    if (g >= 0 && other >> g & 1) { R.autop |= 1 << R.i; place_step(); return; }
    int bad = -1; for (int k = 0; k < 55 && bad < 0; k++) if (other >> k & 1 && k != g) { bool later = false; for (int i = R.i; i < c->n; i++) later |= gpio_of(c->st[i].pin) == k; if (!later) bad = pin_of(k); }
    if (bad != R.bad) { R.bad = bad; view(V_WIRE); }
}
/* ---- try it ---- */
static void yes_cb(lv_event_t *e) { (void)e; view(V_WORKS); }
static void no_cb(lv_event_t *e) { (void)e; view(V_HELP); }
static void ask(lv_obj_t *f, int x, int w) { lab(f, x + 4, MH - 56 - 32, w, cur()->ask, fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true), T.text); big(f, x, MH - 56, (w - 10) / 2, "Yes", AMB, INK, yes_cb, NULL); big(f, x + (w + 10) / 2, MH - 56, (w - 10) / 2, "No", T.row, T.text, no_cb, NULL); }
static void seg_show(int n) { for (int i = 0; i < 3; i++) if (seg_[i]) { bool on = i == n; lv_obj_set_style_bg_opa(seg_[i], on ? 255 : 0, 0); lv_obj_set_style_text_color(lv_obj_get_child(seg_[i], 0), COL(on ? T.bg : T.text), 0); } }
static void seg3(lv_obj_t *f, int x, int y, int w, const char *const *n, lv_event_cb_t cb)
{
    lv_obj_t *o = box(f, x, y, w, 56); bg(o, T.row, 28); int k = (w - 10) / 3;
    for (int i = 0; i < 3; i++) { lv_obj_t *b = seg_[i] = box(o, 5 + i * k, 5, k, 46); bg(b, T.text, 23); lv_obj_t *l = txt(b, n[i], fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true), T.text); lv_obj_center(l); tap(b, cb, (void *)(intptr_t)i); }
}
static lv_obj_t *slide(lv_obj_t *f, int x, int y, int w, const char *name, int max, int v, lv_event_cb_t cb)
{
    lv_obj_t *o = box(f, x, y, w, 98); bg(o, T.row, 24); const lv_font_t *ft = fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true); lab(o, 20, 13, 0, name, ft, T.text); l_val = txt(o, "", ft, T.text); lv_obj_align(l_val, LV_ALIGN_TOP_RIGHT, -20, 13);
    lv_obj_t *s = lv_slider_create(o); lv_obj_remove_style_all(s); lv_obj_set_size(s, w - 72, 16); lv_obj_set_pos(s, 36, 60); lv_obj_set_ext_click_area(s, 20); lv_slider_set_range(s, 0, max); lv_slider_set_value(s, v, LV_ANIM_OFF);
    bg(s, T.night ? 0x323A50 : 0xCBD3E0, 8);
    lv_obj_set_style_bg_color(s, COL(AMB), LV_PART_INDICATOR); lv_obj_set_style_bg_opa(s, 255, LV_PART_INDICATOR); lv_obj_set_style_radius(s, 8, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s, COL(AMB), LV_PART_KNOB); lv_obj_set_style_bg_opa(s, 255, LV_PART_KNOB); lv_obj_set_style_radius(s, 20, LV_PART_KNOB); lv_obj_set_style_pad_all(s, 12, LV_PART_KNOB); lv_obj_set_style_border_width(s, 5, LV_PART_KNOB); lv_obj_set_style_border_color(s, COL(T.row), LV_PART_KNOB);
    lv_obj_remove_flag(s, LV_OBJ_FLAG_GESTURE_BUBBLE); lv_obj_add_event_cb(s, cb, LV_EVENT_VALUE_CHANGED, NULL); return s;
}
static lv_obj_t *sl_; static lv_point_precise_t arm[2];
static void led_show(float glow)
{
    int d = R.on ? (int)(320 * (.45f + .55f * glow)) : 0; if (glow < .02f) d = 0;
    lv_obj_set_size(o_a, d, d); lv_obj_set_style_radius(o_a, d / 2, 0); lv_obj_align(o_a, LV_ALIGN_CENTER, 0, 0); plat_part_set(R.on ? glow : 0);
}
static void led_words(void) { char b[12]; snprintf(b, sizeof b, "%d%%", (int)R.val); set_text(l_val, b); lv_obj_set_style_bg_color(o_b, COL(R.on ? AMB : T.night ? 0x323A50 : 0xCBD3E0), 0); lv_obj_set_x(o_c, R.on ? 49 : 5); seg_show(R.mode); led_show(R.val / 100); }
static void led_flip(lv_event_t *e) { (void)e; R.on = !R.on; R.ph = 0; led_words(); }
static void led_level(lv_event_t *e) { R.val = lv_slider_get_value(lv_event_get_target_obj(e)); R.on = true; led_words(); }
static void led_mode(lv_event_t *e) { R.mode = (intptr_t)lv_event_get_user_data(e); R.on = true; R.ph = 0; led_words(); }
static void servo_words(void)
{
    char b[12]; int a = lroundf(R.val); snprintf(b, sizeof b, "%d\xC2\xB0", a); set_text(l_val, b); set_text(l_big, b);
    float t = a * 3.14159f / 180; arm[0].x = 170 - lroundf(-14 * cosf(t)); arm[0].y = 198 + lroundf(14 * sinf(t)); arm[1].x = 170 - lroundf(92 * cosf(t)); arm[1].y = 198 - lroundf(92 * sinf(t)); lv_line_set_points_mutable(o_a, arm, 2);
    lv_obj_set_pos(o_b, 170 - lroundf(90 * cosf(t)) - 5, 198 - lroundf(90 * sinf(t)) - 5); set_text(o_c, R.move ? "Stop" : "Move back and forth"); seg_show(a == 0 ? 0 : a == 90 ? 1 : a == 180 ? 2 : -1); plat_part_set(R.val);
}
static void servo_slide(lv_event_t *e) { R.val = lv_slider_get_value(lv_event_get_target_obj(e)); R.move = false; servo_words(); }
static void servo_seg(lv_event_t *e) { R.val = 90 * (intptr_t)lv_event_get_user_data(e); R.move = false; lv_slider_set_value(sl_, R.val, LV_ANIM_OFF); servo_words(); }
static void servo_move(lv_event_t *e) { (void)e; R.move = !R.move; servo_words(); }
static void run_step(lv_timer_t *t)
{
    (void)t; int p = cur()->part; robo_t r; char b[64]; plat_part_get(&r);
    if (p == PT_LED && R.on && R.mode) { R.ph += .02f; float k = R.mode == 1 ? (fmodf(R.ph, 1.f) < .5f ? 1 : 0) : .5f - .5f * cosf(R.ph * 3.1416f); led_show(R.val / 100 * k); }
    if (p == PT_SERVO && R.move) { R.val += R.dir * 1.6f; if (R.val >= 180) { R.val = 180; R.dir = -1; } if (R.val <= 0) { R.val = 0; R.dir = 1; } lv_slider_set_value(sl_, R.val, LV_ANIM_OFF); servo_words(); }
    if (p == PT_SONAR) {
        if (r.heard) { snprintf(b, sizeof b, "%d", (int)lroundf(r.cm)); set_text(l_big, b); int x = 150 + LV_CLAMP(0, (int)(r.cm * 4.4f), 215); if (abs(lv_obj_get_x(o_a) - x) > 1) lv_obj_set_x(o_a, (lv_obj_get_x(o_a) * 2 + x) / 3); } else set_text(l_big, "\xE2\x80\x93");
        lv_obj_set_style_text_color(l_ok, COL(r.heard ? T.accent : T.text2), 0); set_text(l_ok, r.heard ? IC_CHECK_CIRCLE : IC_WARNING_CIRCLE);
        set_text(l_sub, r.heard ? "It works. The number follows your hand." : "No answer yet. Check the red wire in 5V and the Echo wire.");
    }
    if (p == PT_BUTTON) {
        set_text(l_big, r.pressed ? "Pressed" : "Not pressed"); snprintf(b, sizeof b, r.presses == 1 ? "1 press so far" : "%d presses so far", r.presses); set_text(l_val, b);
        bg(o_a, r.pressed ? AMB : T.row, 30); lv_obj_set_style_text_color(l_big, COL(r.pressed ? INK : T.text), 0); lv_obj_set_style_text_color(l_val, COL(r.pressed ? INK : T.text), 0); lv_obj_set_y(o_b, r.pressed ? 142 : 104);
        lv_obj_set_style_text_color(l_ok, COL(r.presses ? T.accent : T.text2), 0); set_text(l_ok, r.presses ? IC_CHECK_CIRCLE : IC_INFO); set_text(l_sub, r.presses ? "It works. The board feels every press." : "Waiting for the first press.");
    }
}
static void run_gone(lv_event_t *e) { (void)e; if (run_t) lv_timer_delete(run_t); run_t = NULL; for (int i = 0; i < 3; i++) seg_[i] = NULL; }
static void verdict(lv_obj_t *f, int x, int y, int w, int h) { lv_obj_t *o = box(f, x, y, w, h); bg(o, T.row, 22); l_ok = txt(o, IC_INFO, &ic32, T.text2); lv_obj_align(l_ok, LV_ALIGN_LEFT_MID, 14, 0); l_sub = txt(o, "", fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size), false), T.text); lv_obj_set_width(l_sub, w - 72); lv_obj_align(l_sub, LV_ALIGN_LEFT_MID, 58, 0); }
static void v_run(lv_obj_t *f)
{
    static const char *const M[] = { "Steady", "Blink", "Fade" }, *const A[] = { "0\xC2\xB0", "90\xC2\xB0", "180\xC2\xB0" };
    int p = cur()->part, x = 360, w = MW - 360; char b[80];
    if (R.fresh || page_entering) { R.on = true; R.mode = 0; R.ph = 0; R.move = false; R.dir = 1; R.val = p == PT_LED ? 80 : 90; if (!plat_part_start(p)) { robo_t r; plat_part_get(&r); toast(IC_WARNING_CIRCLE, T.danger, r.problem ? r.problem : "This part couldn't be started"); } }
    lv_obj_add_event_cb(f, run_gone, LV_EVENT_DELETE, NULL);
    const lv_font_t *fb = fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true);
    if (p == PT_LED) {
        lv_obj_t *a = box(f, 0, 0, 340, MH); bg(a, 0x2A2723, 30); o_a = box(a, 0, 0, 10, 10); bg(o_a, AMB, 5); lv_obj_t *q = pic(a, P_L_LED); lv_obj_center(q); chip(a, "GPIO 5");
        lv_obj_t *r = box(f, x, 0, w, 70); bg(r, T.row, 24); lv_obj_t *l = txt(r, "Light", fb, T.text); lv_obj_align(l, LV_ALIGN_LEFT_MID, 20, 0);
        o_b = box(r, w - 106, 11, 92, 48); bg(o_b, AMB, 24); o_c = box(o_b, 49, 5, 38, 38); bg(o_c, 0xFFFFFF, 19); tap(o_b, led_flip, NULL); lv_obj_set_ext_click_area(o_b, 10);
        slide(f, x, 82, w, "Brightness", 100, R.val, led_level); seg3(f, x, 192, w, M, led_mode); ask(f, x, w); led_words();
    } else if (p == PT_SERVO) {
        lv_obj_t *a = box(f, 0, 0, 340, MH); bg(a, AMB, 30); chip(a, "GPIO 2");
        lv_obj_t *c = lv_arc_create(a); lv_obj_remove_style_all(c); lv_obj_set_size(c, 274, 274); lv_obj_set_pos(c, 33, 61); lv_arc_set_bg_angles(c, 180, 360); lv_arc_set_value(c, 0); lv_obj_set_style_arc_width(c, 14, 0); lv_obj_set_style_arc_color(c, COL(0xCB8B02), 0); lv_obj_set_style_arc_rounded(c, true, 0); lv_obj_remove_flag(c, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_t *q = box(a, 112, 170, 116, 92); bg(q, 0x1C7FB4, 16); q = box(a, 92, 214, 156, 16); bg(q, 0x0E5F88, 6); q = box(a, 143, 171, 54, 54); bg(q, 0x0E5F88, 27);
        o_a = lv_line_create(a); lv_obj_set_style_line_width(o_a, 24, 0); lv_obj_set_style_line_rounded(o_a, true, 0); lv_obj_set_style_line_color(o_a, lv_color_white(), 0); q = box(a, 163, 191, 14, 14); bg(q, INK, 7); o_b = box(a, 0, 0, 10, 10); bg(o_b, 0x0E5F88, 5);
        l_big = txt(a, "", fnt(F_BIG, true), INK); lv_obj_align(l_big, LV_ALIGN_BOTTOM_MID, 0, -14);
        sl_ = slide(f, x, 0, w, "Turn", 180, R.val, servo_slide); seg3(f, x, 110, w, A, servo_seg); lv_obj_t *m = big(f, x, 178, w, "", T.row, T.text, servo_move, NULL); o_c = lv_obj_get_child(m, 0); ask(f, x, w); servo_words();
    } else if (p == PT_SONAR) {
        lv_obj_t *a = box(f, 0, 0, 420, MH); bg(a, TAU, 30); lv_obj_t *q = pic(a, P_SIDE); lv_obj_set_pos(q, 26, 123); chip(a, "GPIO 3 and GPIO 4");
        for (int i = 0; i < 3; i++) { lv_obj_t *c = lv_arc_create(a); lv_obj_remove_style_all(c); int s = 50 + i * 60; lv_obj_set_size(c, s * 2, s * 2); lv_obj_set_pos(c, 66 + i * 14 - s, 183 - s); lv_arc_set_bg_angles(c, 322, 38); lv_arc_set_value(c, 0); lv_obj_set_style_arc_width(c, 7, 0); lv_obj_set_style_arc_rounded(c, true, 0); lv_obj_set_style_arc_color(c, lv_color_mix(COL(INK), COL(TAU), 255 - i * 85), 0); lv_obj_remove_flag(c, LV_OBJ_FLAG_CLICKABLE); }
        o_a = box(a, 260, 83, 46, 200); bg(o_a, CORAL, 23);
        x = 436; w = MW - x; q = box(f, x, 0, w, 158); bg(q, T.row, 30); l_big = txt(q, "\xE2\x80\x93", fnt(F_HUGE, true), T.text); lv_obj_set_style_text_font(l_big, &fs_60, 0); lv_obj_align(l_big, LV_ALIGN_CENTER, 0, -14); q = txt(q, "centimeters", fnt(F_BODY, false), T.text2); lv_obj_align(q, LV_ALIGN_BOTTOM_MID, 0, -18);
        verdict(f, x, 168, w, 84); lab(f, x + 4, 260, w - 4, "Move your hand closer and further away.", fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size) - 1 + (cfg.text_size == 0), false), T.text2); big(f, x, MH - 56, w, "Done", AMB, INK, back_to_parts, NULL);
    } else {
        lv_obj_t *a = box(f, 0, 0, 340, MH); bg(a, BLU, 30); o_b = box(a, 102, 104, 136, 100); bg(o_b, CORAL, 26); lv_obj_t *q = box(o_b, 18, 14, 56, 15); bg(q, 0xFFB0A4, 7); q = box(a, 66, 174, 208, 124); bg(q, 0x1F1C18, 30); chip(a, "GPIO 21");
        o_a = box(f, x, 0, w, 168); bg(o_a, T.row, 30); l_big = txt(o_a, "", fnt(F_BIG, true), T.text); lv_obj_align(l_big, LV_ALIGN_CENTER, 0, -16); l_val = txt(o_a, "", fnt(F_BODY, false), T.text); lv_obj_align(l_val, LV_ALIGN_CENTER, 0, 30);
        verdict(f, x, 180, w, 70); lab(f, x + 4, 264, w, "Press the button you connected.", fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size), false), T.text2); big(f, x, MH - 56, w, "Done", AMB, INK, back_to_parts, NULL);
    }
    (void)b; run_t = lv_timer_create(run_step, 20, NULL); run_step(NULL);
}
/* ---- it works, or it doesn't ---- */
static void again_cb(lv_event_t *e) { (void)e; view(V_RUN); }
static void wiring_cb(lv_event_t *e) { (void)e; R.bad = -1; view(V_WIRE); }
static void v_works(lv_obj_t *f)
{
    lv_obj_t *a = box(f, 0, 0, MW, MH); bg(a, AMB, 30); lv_obj_t *o = box(a, 424, 18, 330, 330); bg(o, 0xFFCE66, 165); lv_obj_set_x(o, 396);
    lv_obj_t *p = pic(a, cur()->pic); lv_obj_set_pos(p, 396 + 165 - PART[cur()->pic][2] / 2, 183 - PART[cur()->pic][3] / 2); char b[80];
    lv_obj_t *l = lab(a, 30, 54, 0, "It works!", &fs_60, INK); snprintf(b, sizeof b, "Your %s is good, and so is your wiring.", cur()->low); lab(a, 32, 140, 330, b, fnt(F_SUB, false), INK);
    if (page_entering) { enter_up(l, 0); anim(p, a_ty, 60, 0, 520, 60, NULL); }
    big(a, 30, MH - 86, 208, "Test another part", INK, 0xFFFFFF, back_to_parts, NULL); snprintf(b, sizeof b, "Back to %s", cur()->low); o = big(a, 248, MH - 86, 158, b, AMB, INK, again_cb, NULL); lv_obj_set_style_border_width(o, 3, 0); lv_obj_set_style_border_color(o, COL(INK), 0);
}
static void v_help(lv_obj_t *f)
{
    static const struct { uint8_t p; const char *t, *s; } H[2][3] = { { { P_H_FLIP, "1. Turn it around", "An LED only works one way. Swap its two legs." }, { P_H_GND, "2. Check GND", "Push the black wire all the way into GND." }, { P_H_LEDS, "3. Try another LED", "If a new one lights up, the first is broken." } },
        { { P_H_POWER, "1. Check the power", "Red goes to 5V. Brown goes to GND." }, { P_H_SIGNAL, "2. Check the signal", "The orange wire goes to GPIO 2." }, { P_H_SERVOS, "3. Try another servo", "If a new one moves, the first is broken." } } };
    int k = cur()->part == PT_SERVO;
    for (int i = 0; i < 3; i++) {
        lv_obj_t *c = box(f, i * 252, 0, 240, MH - 70); bg(c, i == 1 ? TAU : CRM, 28); if (page_entering) enter_up(c, i); lv_obj_t *p = pic(c, H[k][i].p); lv_obj_align(p, LV_ALIGN_TOP_MID, 0, 34 + (110 - PART[H[k][i].p][3]) / 2);
        lab(c, 18, 172, 210, H[k][i].t, fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true), INK); lab(c, 18, 204, 208, H[k][i].s, fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size), false), INK);
    }
    big(f, 0, MH - 56, 366, "Try again", AMB, INK, again_cb, NULL); big(f, 378, MH - 56, 366, "Show the wiring", T.row, T.text, wiring_cb, NULL);
}
/* ---- the page ---- */
static void b_part(lv_obj_t *b)
{
    lv_obj_t *f = frame(b);
    switch (R.v) { case V_READY: v_ready(f); break; case V_WIRE: v_wire(f); break; case V_RUN: v_run(f); break; case V_WORKS: v_works(f); break; default: v_help(f); }
}
static void t_part(void) { if (drawings() && R.v != V_RUN) { page_swap(0, false); return; } if (R.v == V_WIRE) wire_tick(); }
static void c_part(void) { plat_part_stop(); plat_pins_watch(false); }
static bool u_part(void)
{
    if (R.v == V_READY) return false;
    view(R.v == V_WIRE ? V_READY : R.v == V_RUN ? V_WIRE : V_RUN); return true;
}
static const char *n_part(void) { return R.v == V_READY || R.v == V_RUN ? cur()->name : R.v == V_WIRE ? (R.i >= cur()->n ? "Everything is connected" : cur()->what) : R.v == V_WORKS ? cur()->name : "Let's find out why"; }
static const char *b_name(void) { return R.v == V_READY ? "Parts" : R.v == V_RUN ? "Wiring" : cur()->name; }

/* ============================================================= all pins */
static int sel = 14; static lv_obj_t *p_name, *p_text; static uint64_t p_used; static uint32_t p_rev;
static void pins_show(void)
{
    static const char *const OWN[][2] = { { "35", "starting up. It is the BOOT button" }, { "34", "starting up" }, { "37", "the computer link" }, { "38", "the computer link" }, { "24", "USB debugging" }, { "25", "USB debugging" }, { "DP", "the USB port" }, { "DM", "the USB port" } };
    for (int i = 0; i < NPIN; i++) { int g = gpio_of(i); G.s.mark[i] = g >= 0 && p_used >> g & 1 ? MK_USED : kind(i); }
    int k = G.s.mark[sel]; const char *n = NAME[sel]; char b[120];
    if (k == MK_USED) snprintf(b, sizeof b, "Something is plugged in here.");
    else if (k == MK_OWN) { snprintf(b, sizeof b, "Shared with the touch screen. Smart sensors can join it."); for (int i = 0; i < 8; i++) if (!strcmp(OWN[i][0], n)) snprintf(b, sizeof b, "The board uses this for %s. Leave it empty.", OWN[i][1]); }
    else if (!strcmp(n, "GND")) snprintf(b, sizeof b, "Ground, the minus side. Every part needs one."); else if (!strcmp(n, "3V3")) snprintf(b, sizeof b, "Always on, 3.3 volts. For sensors."); else if (!strcmp(n, "5V")) snprintf(b, sizeof b, "Always on, 5 volts. For servos. Never join it to a GPIO pin.");
    else if (n[0] == '4' && n[1] >= '6' && n[1] <= '8') snprintf(b, sizeof b, "Free, but its voltage follows the memory card. Pick another if you can."); else snprintf(b, sizeof b, "Free. Good for an LED, a button or a signal wire.");
    set_text(p_name, full(sel)); set_text(p_text, b); lv_obj_update_layout(p_name); lv_obj_set_x(p_text, 22 + lv_obj_get_width(p_name) + 18); lv_obj_set_width(p_text, MW - 60 - lv_obj_get_width(p_name));
    G.calling = sel; G.callst = k; snprintf(G.callt, sizeof G.callt, "%s", full(sel)); show_marks();
}
static void pin_tap(int i) { sel = i; pins_show(); }
static void b_pins(lv_obj_t *b)
{
    lv_obj_t *f = frame(b); G.home_cx = 58.65f; G.home_cy = 57.6f; G.home_w = 53.4f; G.home_h = 21; G.home_tilt = .45f; G.s.part = 0; G.s.nwire = 0; G.tapped = pin_tap;
    stage(f, 0, 0, MW, MH - 76, !page_entering && G.s.w == MW);
    lv_obj_t *o = box(f, 0, MH - 66, MW, 66); bg(o, T.row, 24); p_name = txt(o, "", fnt(F_SUB, true), T.text); lv_obj_align(p_name, LV_ALIGN_LEFT_MID, 22, 0); p_text = txt(o, "", fnt(LV_MIN(F_CAP, F_CAP + 1 - cfg.text_size), false), T.text2); lv_obj_set_align(p_text, LV_ALIGN_LEFT_MID);
    plat_pins_watch(true); pins_show();
}
static void t_pins(void) { drawings(); uint32_t r; uint64_t u = plat_pins_used(&r); if (r && r != p_rev) { p_rev = r; if (u != p_used) { uint64_t n = u & ~p_used; p_used = u; for (int g = 0; g < 55; g++) if (n >> g & 1) sel = pin_of(g); pins_show(); } } }
static void c_pins(void) { plat_pins_watch(false); p_used = 0; p_rev = 0; }
static const char *b_parts(void) { return "Parts"; }

/* ================================================================ parts */
static void part_cb(lv_event_t *e)
{
    int i = (intptr_t)lv_event_get_user_data(e);
    if (i < 4) { R.c = i; R.v = V_READY; R.fresh = true; restart(); page_open(&PG_ROBO_PART); }
    else if (i == 7) page_open(&PG_ROBO_PINS);
    else { static const char *const N[] = { "Buzzer", "Switch", "Temperature" }; char b[60]; snprintf(b, sizeof b, "%s is coming in a later version", N[i - 4]); toast(IC_INFO, T.accent, b); }
}
static void b_robo(lv_obj_t *b)
{
    static const struct { const char *n; uint8_t p; uint32_t c; } P[] = { { "LED", P_LED, CRM }, { "Servo", P_SERVO, AMB }, { "Ultrasonic", P_SONAR, TAU }, { "Button", P_PUSH, BLU }, { "Buzzer", P_BUZZ, CORAL }, { "Switch", P_SWITCH, CRM }, { "Temperature", P_THERMO, BLU }, { "All pins", P_GRID, TAU } };
    drawings(); had = sheet_ok; lv_obj_t *f = frame(b);
    for (int i = 0; i < 8; i++) {
        lv_obj_t *o = box(f, i % 4 * 189, i / 4 * 187, 177, 178); bool soon = i > 3 && i < 7; bg(o, P[i].c, 26); lv_obj_set_style_bg_color(o, lv_color_mix(COL(INK), COL(P[i].c), 40), LV_STATE_PRESSED); lv_obj_t *q = pic(o, P[i].p); lv_obj_align(q, LV_ALIGN_TOP_MID, 0, 16);
        lab(o, 16, 178 - 14 - lv_font_get_line_height(fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true)), 0, P[i].n, fnt(LV_MIN(F_BODY, F_BODY + 1 - cfg.text_size), true), INK);
        if (soon) { lv_obj_t *z = box(o, 0, 10, LV_SIZE_CONTENT, 24); lv_obj_set_align(z, LV_ALIGN_TOP_RIGHT); lv_obj_set_x(z, -10); bg(z, INK, 12); lv_obj_set_style_pad_hor(z, 10, 0); lv_obj_t *l = txt(z, "Soon", &fs_12, 0xFFFFFF); lv_obj_set_align(l, LV_ALIGN_LEFT_MID); }
        tap(o, part_cb, (void *)(intptr_t)i); if (page_entering) enter_up(o, i / 2);
    }
}
static void t_robo(void) { if (drawings()) page_swap(0, false); }
static void c_robo(void)
{
    plat_r3_open(false); G.d.data = NULL;
    if (sheet_ok) { sheet_ok = sheet_asked = sheet_end = false; free(sheet); sheet = NULL; }        // 2 MB, unpacked again next time
}
const page_t PG_ROBO = { .title = "What do you have?", .build = b_robo, .tick = t_robo, .closed = c_robo },
    PG_ROBO_PART = { .title = "Part", .build = b_part, .tick = t_part, .closed = c_part, .up = u_part, .name = n_part, .up_name = b_name },
    PG_ROBO_PINS = { .title = "All pins", .build = b_pins, .tick = t_pins, .closed = c_pins, .up_name = b_parts };
