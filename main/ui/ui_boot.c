// Start-up: drifting light dust, a ring draws itself around the x, then the names open out from it.
#include "ui.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define ND 44
#define CX 400
#define CY 226
static struct { lv_obj_t *o; float x, y, vx, vy, ph, amp; uint8_t a; } dust[ND];
static lv_obj_t *root, *cover, *arc, *arc2, *glow, *by, *cross, *line_;
static lv_timer_t *tmr;
static volatile bool loaded;
static bool closing;
static uint32_t t0;
static float rnd(float a, float b) { return a + (b - a) * (lv_rand(0, 10000) / 10000.f); }

static void dust_step(lv_timer_t *t)
{
    (void)t;
    uint32_t now = lv_tick_get();
    float s = (now - t0) / 1000.f;
    for (int i = 0; i < ND; i++) {
        dust[i].x += dust[i].vx; dust[i].y += dust[i].vy;
        if (dust[i].x > 815) dust[i].x = -20;
        if (dust[i].y < -25) dust[i].y = 490;
        lv_obj_set_pos(dust[i].o, (int)dust[i].x, (int)(dust[i].y + sinf(s * .9f + dust[i].ph) * dust[i].amp));
        float tw = .62f + .38f * sinf(s * 1.7f + dust[i].ph * 3);
        lv_obj_set_style_image_opa(dust[i].o, (lv_opa_t)(dust[i].a * tw * LV_MIN(1.f, s / 1.2f)), 0);
    }
    if (loaded && now - t0 > 4700 && !closing) {
        closing = true;
        lv_obj_move_foreground(cover);
        void fin(lv_anim_t *a);
        anim(cover, a_opa, 0, 255, 420, 0, fin);
    }
}
static void gone(lv_anim_t *a) { (void)a; lv_obj_delete(root); root = NULL; }
void fin(lv_anim_t *a)
{
    (void)a;
    lv_timer_delete(tmr);
    lv_obj_remove_flag(g_home, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(lv_screen_active(), COL(T.bg), 0);
    lv_obj_t *c;
    while ((c = lv_obj_get_child(root, 0)) != cover) lv_obj_delete(c);
    home_enter();
    bar_show(true);
    anim(cover, a_opa, 255, 0, 650, 60, gone);
}
static void a_sweep(void *o, int32_t v) { lv_arc_set_angles(o, 270 + v / 6, 270 + v / 6 + v); }
static void a_ring(void *o, int32_t v)
{
    lv_obj_set_size(o, 132 + v, 132 + v);
    lv_obj_set_pos(o, CX - (132 + v) / 2, CY - (132 + v) / 2);
    lv_obj_set_style_arc_opa(o, 255 - v * 255 / 150, LV_PART_INDICATOR);
}
static void a_glow(void *o, int32_t v) { lv_obj_set_style_image_opa(o, v, 0); }
static void a_space(void *o, int32_t v) { lv_obj_set_style_text_letter_space(o, v, 0); }
static void a_w(void *o, int32_t v) { lv_obj_set_width(o, v); lv_obj_set_x(o, CX - v / 2); }

static lv_obj_t *mkarc(int size, int w, uint32_t c)
{
    lv_obj_t *a = lv_arc_create(root);
    lv_obj_remove_style_all(a);
    lv_obj_remove_flag(a, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(a, size, size);
    lv_obj_set_pos(a, CX - size / 2, CY - size / 2);
    lv_obj_set_style_arc_width(a, w, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(a, COL(c), LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(a, 255, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(a, true, LV_PART_INDICATOR);
    lv_arc_set_angles(a, 270, 270);
    return a;
}
static int word(const char *w, const lv_font_t *f, int x, int from, int delay, bool rev)
{
    int n = strlen(w), start = x;
    for (int i = 0; i < n; i++) {
        char s[2] = { w[i], 0 };
        lv_obj_t *l = txt(root, s, f, 0xFFFFFF);
        lv_obj_set_pos(l, x, CY - lv_font_get_line_height(f) / 2);
        int d = delay + (rev ? n - 1 - i : i) * 62;
        anim(l, a_tx, from - x, 0, 760, d, NULL);
        anim(l, a_opa, 0, 255, 620, d, NULL);
        x += lv_font_get_glyph_width(f, w[i], w[i + 1]);
    }
    return x - start;
}
static int width(const char *w, const lv_font_t *f) { int x = 0; for (; *w; w++) x += lv_font_get_glyph_width(f, w[0], w[1]); return x; }

void ui_loading_done(void) { loaded = true; }
void boot_start(void)
{
    t0 = lv_tick_get();
    LV_FONT_DECLARE(fr_48) LV_FONT_DECLARE(fr_20)
    root = box(lv_screen_active(), 0, 0, SW, SH);
    lv_obj_t *im = lv_image_create(root);
    lv_image_set_src(im, &art_boot);
    lv_obj_set_pos(im, -20, 0);
    glow = lv_image_create(root);
    lv_image_set_src(glow, &spr_glow);
    lv_obj_set_pos(glow, CX - 130, CY - 130);
    lv_obj_set_style_image_recolor(glow, COL(0x6FA2FF), 0); lv_obj_set_style_image_recolor_opa(glow, 255, 0);
    for (int i = 0; i < ND; i++) {
        int k = i % 11 == 0 ? 2 : i % 3 == 0 ? 1 : 0;
        lv_obj_t *o = dust[i].o = lv_image_create(root);
        lv_image_set_src(o, k == 2 ? &spr_dot_l : k ? &spr_dot_m : &spr_dot_s);
        uint32_t c = i % 4 == 0 ? 0xFFD9A8 : i % 4 == 1 ? 0xA9C8FF : 0xFFFFFF;
        lv_obj_set_style_image_recolor(o, COL(c), 0); lv_obj_set_style_image_recolor_opa(o, 255, 0);
        lv_obj_set_style_image_opa(o, 0, 0);
        dust[i].x = rnd(-10, 800); dust[i].y = 480 - powf(rnd(0, 1), 1.4f) * 470;
        dust[i].vx = rnd(.10f, .42f) * (k + 1); dust[i].vy = -rnd(.03f, .22f) * (k + 1);
        dust[i].ph = rnd(0, 6.28f); dust[i].amp = rnd(2, 9); dust[i].a = k == 2 ? 120 : k ? 190 : 210;
    }
    const lv_font_t *f = &fr_48;
    const char *L = "Haider", *R = "Showaib";
    int wl = width(L, f), wr = width(R, f), xw = lv_font_get_glyph_width(f, 0xD7, 0), gap = 20;
    int total = wl + gap + xw + gap + wr, x0 = CX - total / 2, xc = x0 + wl + gap;
    arc = mkarc(132, 3, 0xFFFFFF); arc2 = mkarc(160, 1, 0x8FB4FF);
    cross = txt(root, "\xC3\x97", f, 0xFFFFFF);
    lv_obj_set_pos(cross, xc, CY - lv_font_get_line_height(f) / 2);
    int off = CX - xw / 2 - xc;

    anim(glow, a_glow, 0, 150, 1100, 350, NULL);
    anim(cross, a_opa, 0, 255, 700, 550, NULL);
    lv_obj_set_style_translate_x(cross, off, 0);
    anim(arc, a_sweep, 0, 360, 1500, 450, NULL);
    anim(arc2, a_sweep, 0, 360, 1700, 600, NULL);
    anim(arc, a_ring, 0, 150, 900, 2000, NULL);
    anim(arc2, a_ring, 28, 150, 1100, 2050, NULL);
    lv_obj_set_size(arc, 132, 132); lv_obj_set_pos(arc, CX - 66, CY - 66); lv_obj_set_style_arc_opa(arc, 255, LV_PART_INDICATOR);
    // the x glides to its place in the line while the names open outwards from it
    lv_anim_t a; lv_anim_init(&a);
    lv_anim_set_var(&a, cross); lv_anim_set_exec_cb(&a, a_tx); lv_anim_set_values(&a, off, 0);
    lv_anim_set_duration(&a, 800); lv_anim_set_delay(&a, 2050); lv_anim_set_path_cb(&a, ease); lv_anim_start(&a);
    word(L, f, x0, xc - 6, 2100, true);
    word(R, f, xc + xw + gap, xc + 6, 2100, false);
    by = txt(root, "Project by", &fr_20, 0xC9D6F2);
    lv_obj_set_width(by, 400); lv_obj_set_style_text_align(by, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(by, CX - 200, CY - 74);
    anim(by, a_opa, 0, 255, 900, 2750, NULL);
    anim(by, a_space, 9, 2, 1200, 2750, NULL);
    line_ = box(root, CX, CY + 48, 0, 2);
    bg(line_, 0x7FAAFF, 1);
    anim(line_, a_w, 0, 210, 1100, 2900, NULL);
    cover = box(root, 0, 0, SW, SH);
    bg(cover, 0x000000, 0);
    anim(cover, a_opa, 255, 0, 900, 0, NULL);
    tmr = lv_timer_create(dust_step, 16, NULL);
}
