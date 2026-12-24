// Faster RGB565 mixing for LVGL: two pixels at a time, same result as lv_color_16_16_mix().
#pragma once
#include "lvgl.h"
#include "src/draw/sw/blend/lv_draw_sw_blend_private.h"
#if defined(ESP_PLATFORM)
#define HXS_FAST __attribute__((noinline, section(".iram1.lvgl")))
#else
#define HXS_FAST __attribute__((noinline))
#endif
#define HXS_A 0x07E0F81Fu       // green of the upper pixel, red and blue of the lower one
#define HXS_B 0x07C0F83Fu       // the other three channels, shifted down by 5

static inline uint16_t hxs_mix1(uint32_t s, uint32_t d, uint32_t m)      // m: 0..32
{
    s = (s | s << 16) & HXS_A; d = (d | d << 16) & HXS_A;
    d = ((((s - d) * m) >> 5) + d) & HXS_A;
    return (uint16_t)(d | d >> 16);
}
static inline uint32_t hxs_mix2(uint32_t s, uint32_t d, uint32_t m)
{
    uint32_t da = d & HXS_A, db = (d >> 5) & HXS_B;
    da = ((((s & HXS_A) - da) * m >> 5) + da) & HXS_A;
    db = (((((s >> 5) & HXS_B) - db) * m >> 5) + db) & HXS_B;
    return da | db << 5;
}
static HXS_FAST __attribute__((unused)) lv_result_t hxs_img_opa(lv_draw_sw_blend_image_dsc_t *t)
{
    uint32_t m = (t->opa + 4u) >> 3;
    const uint8_t *sr = t->src_buf; uint8_t *dr = t->dest_buf;
    for (int32_t y = t->dest_h; y > 0; y--, sr += t->src_stride, dr += t->dest_stride) {
        const uint16_t *s = (const uint16_t *)sr; uint16_t *d = (uint16_t *)dr;
        int32_t n = t->dest_w;
        if (n && ((lv_uintptr_t)d & 2)) { *d = hxs_mix1(*s, *d, m); d++; s++; n--; }
        uint32_t *d2 = (uint32_t *)d;
        if (((lv_uintptr_t)s & 2) == 0) {
            const uint32_t *s2 = (const uint32_t *)s;
            for (; n >= 4; n -= 4, d2 += 2, s2 += 2) { uint32_t a = d2[0], b = d2[1]; d2[0] = hxs_mix2(s2[0], a, m); d2[1] = hxs_mix2(s2[1], b, m); }
            s = (const uint16_t *)s2;
        } else
            for (; n >= 2; n -= 2, d2++, s += 2) *d2 = hxs_mix2(s[0] | (uint32_t)s[1] << 16, *d2, m);
        for (d = (uint16_t *)d2; n > 0; n--, d++, s++) *d = hxs_mix1(*s, *d, m);
    }
    return LV_RESULT_OK;
}
static HXS_FAST __attribute__((unused)) lv_result_t hxs_fill_opa(lv_draw_sw_blend_fill_dsc_t *t)
{
    uint32_t m = (t->opa + 4u) >> 3, c = lv_color_to_u16(t->color), k = 32 - m;
    uint32_t c2 = c | c << 16, sa = (c2 & HXS_A) * m, sb = ((c2 >> 5) & HXS_B) * m;
    uint8_t *dr = t->dest_buf;
    (void)k; (void)sa; (void)sb;
    for (int32_t y = t->dest_h; y > 0; y--, dr += t->dest_stride) {
        uint16_t *d = (uint16_t *)dr; int32_t n = t->dest_w;
        if (n && ((lv_uintptr_t)d & 2)) { *d = hxs_mix1(c, *d, m); d++; n--; }
        uint32_t *d2 = (uint32_t *)d;
        for (; n >= 4; n -= 4, d2 += 2) { uint32_t a = d2[0], b = d2[1]; d2[0] = hxs_mix2(c2, a, m); d2[1] = b == a ? d2[0] : hxs_mix2(c2, b, m); }
        for (d = (uint16_t *)d2; n > 0; n--, d++) *d = hxs_mix1(c, *d, m);
    }
    return LV_RESULT_OK;
}
static HXS_FAST __attribute__((unused)) lv_result_t hxs_fill_mask(lv_draw_sw_blend_fill_dsc_t *t, uint32_t opa)
{
    uint16_t c = lv_color_to_u16(t->color);
    const uint8_t *mr = t->mask_buf; uint8_t *dr = t->dest_buf;
    for (int32_t y = t->dest_h; y > 0; y--, mr += t->mask_stride, dr += t->dest_stride) {
        uint16_t *d = (uint16_t *)dr;
        for (int32_t x = 0, w = t->dest_w; x < w; x++) {
            uint32_t a = mr[x];
            if (!a) continue;
            if (opa < 255) a = a * opa >> 8;
            d[x] = a == 255 ? c : hxs_mix1(c, d[x], (a + 4) >> 3);
        }
    }
    return LV_RESULT_OK;
}
#define LV_DRAW_SW_RGB565_BLEND_NORMAL_TO_RGB565_WITH_OPA(dsc) hxs_img_opa(dsc)
#define LV_DRAW_SW_COLOR_BLEND_TO_RGB565_WITH_OPA(dsc) hxs_fill_opa(dsc)
#define LV_DRAW_SW_COLOR_BLEND_TO_RGB565_WITH_MASK(dsc) hxs_fill_mask(dsc, 255)
#define LV_DRAW_SW_COLOR_BLEND_TO_RGB565_MIX_MASK_OPA(dsc) hxs_fill_mask(dsc, (dsc)->opa)
