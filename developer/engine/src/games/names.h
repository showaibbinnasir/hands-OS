// Made by import_games.py from commit b4ed2fe0b25639d3caa64a74b32fbc771494413f 2026-12-22. Included before every game file.
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
void game_keep(void **p);                     // a picture the game never frees: taken back when it ends
void *game_fast(size_t n, unsigned caps);     // fast memory, but only while enough is left for Wi-Fi
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#define heap_caps_malloc(n, c) game_fast(n, c)
#endif
#define blend50 gm_blend50
#define blit gm_blit
#define disc gm_disc
#define disc_blend gm_disc_blend
#define disc_blend_f gm_disc_blend_f
#define disc_f gm_disc_f
#define drag gm_drag
#define ellipse gm_ellipse
#define ellipse_blend gm_ellipse_blend
#define ellipse_blend_f gm_ellipse_blend_f
#define ellipse_f gm_ellipse_f
#define g_clip0 gm_g_clip0
#define g_clip1 gm_g_clip1
#define g_gh gm_g_gh
#define g_gs gm_g_gs
#define g_gw gm_g_gw
#define g_scr gm_g_scr
#define gfx_clear gm_gfx_clear
#define gfx_set_scale gm_gfx_set_scale
#define hspan gm_hspan
#define input_touches gm_input_touches
#define input_update gm_input_update
#define lerp565 gm_lerp565
#define line gm_line
#define plat_doom_available gm_plat_doom_available
#define plat_dual gm_plat_dual
#define plat_get_touch gm_plat_get_touch
#define plat_launch_doom gm_plat_launch_doom
#define plat_load gm_plat_load
#define plat_ms gm_plat_ms
#define plat_present gm_plat_present
#define plat_save gm_plat_save
#define plat_set_hires gm_plat_set_hires
#define plat_us gm_plat_us
#define press_in gm_press_in
#define pset gm_pset
#define pset_f gm_pset_f
#define rect gm_rect
#define rect_blend gm_rect_blend
#define rect_dark gm_rect_dark
#define rect_outline gm_rect_outline
#define ring gm_ring
#define round_rect gm_round_rect
#define shade565 gm_shade565
#define snd_get_volume gm_snd_get_volume
#define snd_play gm_snd_play
#define snd_set_volume gm_snd_set_volume
#define tap gm_tap
#define tap_in gm_tap_in
#define text gm_text
#define text_center gm_text_center
#define text_shadow gm_text_shadow
#define text_width gm_text_width
#define thick_line gm_thick_line
#define touch_down gm_touch_down
#define touch_pos gm_touch_pos
#define tri gm_tri
