// Runs an app from the App Store. Apps are written in Lua and only get what is listed here: the screen, fingers, sound and one saved text.
// They can't reach files, the network or the rest of hands OS. An app that breaks or stops answering is closed, and the board carries on.
#include "../games/names.h"
#include "../games/platform.h"
#include "../lua/lua.h"
#include "../lua/lauxlib.h"
#include "../lua/lualib.h"
#include "apps.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#define BIG_REALLOC(p, n) heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM)
#else
#define BIG_REALLOC(p, n) realloc(p, n)
#endif
#define HEAP (5 * 1024 * 1024)
#define PICS (3 * 1024 * 1024)
#define WAVES (3 * 1024 * 1024)       // recordings, unpacked: about 70 seconds at 22 kHz
#define SAVE_MAX 4000
#ifndef HOOK
#define HOOK 20000                // instructions between two looks at the clock
#endif
#define HANG 4000                 // ms without an answer
uint32_t *pic_argb(const uint8_t *f, int len, int *w, int *h); void pic_free(void *p);
static const uint8_t *B; static size_t BN; static app_info_t I; static char key[16];
static size_t used, pics, waves; static uint32_t t0; static bool leave_; static touch_state_t F;
static void *mem(void *u, void *p, size_t o, size_t n)
{
    (void)u; if (!p) o = 0;
    if (!n) { free(p); used -= o; return NULL; }
    if (n > o && used - o + n > HEAP) return NULL;
    void *q = BIG_REALLOC(p, n); if (q) used += n - o;
    return q;
}
uint32_t app_ticks;                                // how much the app has computed, in steps of HOOK instructions
static void watch(lua_State *L, lua_Debug *d) { (void)d; app_ticks++; if (plat_ms() - t0 > HANG) luaL_error(L, "It stopped answering"); }
/* ---- what an app can do ---- */
static float num(lua_State *L, int i) { return luaL_checknumber(L, i); }
static int col(lua_State *L, int i) { return (int)luaL_checknumber(L, i) & 0xFFFFFF; }
static int alpha(lua_State *L, int i) { float a = luaL_optnumber(L, i, 1); return a >= 1 ? 255 : a > 0 ? (int)(a * 255) : 0; }
static int l_cls(lua_State *L) { dr_cls(col(L, 1)); return 0; }
static int l_rect(lua_State *L) { dr_rect(num(L, 1), num(L, 2), num(L, 3), num(L, 4), 0, col(L, 5), alpha(L, 6)); return 0; }
static int l_rrect(lua_State *L) { dr_rect(num(L, 1), num(L, 2), num(L, 3), num(L, 4), num(L, 5), col(L, 6), alpha(L, 7)); return 0; }
static int l_grad(lua_State *L) { dr_grad(num(L, 1), num(L, 2), num(L, 3), num(L, 4), col(L, 5), col(L, 6)); return 0; }
static int l_circle(lua_State *L) { dr_circle(num(L, 1), num(L, 2), num(L, 3), col(L, 4), alpha(L, 5)); return 0; }
static int l_ring(lua_State *L) { dr_ring(num(L, 1), num(L, 2), num(L, 3), num(L, 4), col(L, 5), alpha(L, 6)); return 0; }
static int l_line(lua_State *L) { dr_line(num(L, 1), num(L, 2), num(L, 3), num(L, 4), num(L, 5), col(L, 6), alpha(L, 7)); return 0; }
static int l_tri(lua_State *L) { float p[6]; for (int i = 0; i < 6; i++) p[i] = num(L, i + 1); dr_tri(p, col(L, 7), alpha(L, 8)); return 0; }
static int l_text(lua_State *L)                 // read the numbers first: turning the value into text puts one more thing on the stack
{
    static const char *const A[] = { "left", "center", "right", NULL };
    float x = num(L, 2), y = num(L, 3); int size = num(L, 4), c = col(L, 5), al = luaL_checkoption(L, 6, "left", A), a = alpha(L, 7);
    dr_text(luaL_tolstring(L, 1, NULL), x, y, size, c, al, a); return 0;
}
static int l_textw(lua_State *L) { int s = num(L, 2); lua_pushinteger(L, dr_width(luaL_tolstring(L, 1, NULL), s)); return 1; }
static int l_image(lua_State *L)
{
    const char *n = luaL_checkstring(L, 1); uint32_t o, l; if (!hap_find(B, BN, n, &o, &l) || o > BN || l > BN - o) return luaL_error(L, "there is no picture called %s", n);
    pict_t *p = lua_newuserdatauv(L, sizeof *p, 0); *p = (pict_t){ 0 }; luaL_setmetatable(L, "picture");
    p->px = pic_argb(B + o, l, &p->w, &p->h); if (!p->px) return luaL_error(L, "the picture %s can't be read", n);
    pics += p->w * p->h * 4; if (pics > PICS) return luaL_error(L, "too many pictures");
    return 1;
}
static int l_image_gc(lua_State *L) { pict_t *p = luaL_checkudata(L, 1, "picture"); if (p->px) { dr_flush(); pics -= p->w * p->h * 4; pic_free(p->px); p->px = NULL; } return 0; }
static int l_draw(lua_State *L) { pict_t *p = luaL_checkudata(L, 1, "picture"); if (p->px) dr_pict(p, 0, p->w, lroundf(num(L, 2)), lroundf(num(L, 3)), luaL_optnumber(L, 4, -1), alpha(L, 5)); return 0; }
static int l_sprite(lua_State *L) { pict_t *p = luaL_checkudata(L, 1, "picture"); int n = num(L, 2), i = num(L, 3); if (p->px && n > 0 && i >= 0 && i < n) dr_pict(p, p->w / n * i, p->w / n, lroundf(num(L, 4)), lroundf(num(L, 5)), luaL_optnumber(L, 6, -1), alpha(L, 7)); return 0; }
static int l_touches(lua_State *L) { for (int i = 0; i < F.n; i++) { lua_pushinteger(L, F.x[i] * 2); lua_pushinteger(L, F.y[i] * 2); } return F.n * 2; }
static int l_tone(lua_State *L) { float a = num(L, 1), b = luaL_optnumber(L, 2, a); snd_play(a, b, luaL_optnumber(L, 3, 80), luaL_optnumber(L, 4, 0), luaL_optnumber(L, 5, .3)); return 0; }
typedef struct { int16_t *p; int n, hz; } wave_t;
static int l_sound(lua_State *L)
{
    const char *n = luaL_checkstring(L, 1); uint32_t o, l; if (!hap_find(B, BN, n, &o, &l) || o > BN || l > BN - o) return luaL_error(L, "there is no sound called %s", n);
    wave_t *w = lua_newuserdatauv(L, sizeof *w, 0); *w = (wave_t){ 0 }; luaL_setmetatable(L, "sound"); uint32_t a = plat_ms();
    w->p = app_sound_open(B + o, l, WAVES - waves, &w->n, &w->hz); if (!w->p) return luaL_error(L, "the sound %s can't be read, or it is too long", n);
    t0 += plat_ms() - a;                       // unpacking a long one takes a while. That is not the app hanging
    waves += w->n * 2; return 1;
}
static int l_sound_gc(lua_State *L) { wave_t *w = luaL_checkudata(L, 1, "sound"); if (w->p) { snd_clip_stop(w->p); waves -= w->n * 2; free(w->p); w->p = NULL; } return 0; }
static int l_playsound(lua_State *L) { wave_t *w = luaL_checkudata(L, 1, "sound"); float v = luaL_optnumber(L, 2, 1); if (w->p) snd_clip(w->p, w->n, w->hz, v < 0 ? 0 : v > 2 ? 2 : v, lua_toboolean(L, 3)); return 0; }
static int l_stopsound(lua_State *L) { if (lua_isnoneornil(L, 1)) snd_clip_stop(NULL); else { wave_t *w = luaL_checkudata(L, 1, "sound"); if (w->p) snd_clip_stop(w->p); } return 0; }
static int l_soundpos(lua_State *L) { wave_t *w = luaL_checkudata(L, 1, "sound"); float t = w->p ? snd_clip_at(w->p) : -1; if (t < 0) lua_pushnil(L); else lua_pushnumber(L, t); return 1; }
static uint16_t *layer;                          // a copy of the picture, so an app can draw something once and bring it back quickly
static int l_grab(lua_State *L) { (void)L; if (!layer) layer = BIG_REALLOC(NULL, 800 * 480 * 2); if (!layer) return luaL_error(L, "not enough memory"); COST(fill, 200000); dr_keep(layer, false); return 0; }
static int l_paste(lua_State *L) { (void)L; COST(fill, 200000); if (layer) dr_keep(layer, true); return 0; }
static int l_now(lua_State *L) { lua_pushinteger(L, plat_ms()); return 1; }
static int l_night(lua_State *L) { lua_pushboolean(L, plat_night()); return 1; }
static int l_save(lua_State *L) { size_t n; const char *s = luaL_checklstring(L, 1, &n); if (n > SAVE_MAX) return luaL_error(L, "there is too much to save"); if (n) plat_save(key, s, n); return 0; }
static int l_load(lua_State *L) { IN_BIG static char b[SAVE_MAX]; int n = plat_load_any(key, b, sizeof b); if (n > 0) lua_pushlstring(L, b, n); else lua_pushnil(L); return 1; }
static int l_print(lua_State *L) { char b[160]; size_t o = 0; b[0] = 0; for (int i = 1, n = lua_gettop(L); i <= n && o < sizeof b; i++) { o += snprintf(b + o, sizeof b - o, i > 1 ? " %s" : "%s", luaL_tolstring(L, i, NULL)); lua_pop(L, 1); } plat_app_log(b); return 0; }
static int l_quit(lua_State *L) { (void)L; leave_ = true; return 0; }
static const luaL_Reg API[] = { { "cls", l_cls }, { "rect", l_rect }, { "rrect", l_rrect }, { "grad", l_grad }, { "circle", l_circle }, { "ring", l_ring }, { "line", l_line }, { "tri", l_tri }, { "text", l_text }, { "textw", l_textw }, { "image", l_image }, { "draw", l_draw },
    { "sprite", l_sprite }, { "touches", l_touches }, { "tone", l_tone }, { "sound", l_sound }, { "playsound", l_playsound }, { "stopsound", l_stopsound }, { "soundpos", l_soundpos }, { "grab", l_grab }, { "paste", l_paste }, { "now", l_now }, { "night", l_night }, { "save", l_save }, { "load", l_load }, { "print", l_print }, { "quit", l_quit }, { NULL, NULL } };
static int setup(lua_State *L)                 // everything that could fail for lack of memory happens under protection
{
    static const struct { const char *n; lua_CFunction f; } LIB[] = { { "_G", luaopen_base }, { "math", luaopen_math }, { "string", luaopen_string }, { "table", luaopen_table } };
    for (int i = 0; i < 4; i++) { luaL_requiref(L, LIB[i].n, LIB[i].f, 1); lua_pop(L, 1); }
    static const char *const NO[] = { "dofile", "loadfile", "load", "require", "pcall", "xpcall", "collectgarbage", "rawset", "warn" }; for (int i = 0; i < 9; i++) { lua_pushnil(L); lua_setglobal(L, NO[i]); }
    lua_getglobal(L, "string"); lua_pushnil(L); lua_setfield(L, -2, "dump"); lua_pop(L, 1);
    luaL_newmetatable(L, "picture"); lua_pushcfunction(L, l_image_gc); lua_setfield(L, -2, "__gc"); lua_pop(L, 1);
    luaL_newmetatable(L, "sound"); lua_pushcfunction(L, l_sound_gc); lua_setfield(L, -2, "__gc"); lua_pop(L, 1);
    lua_pushglobaltable(L); luaL_setfuncs(L, API, 0); lua_pop(L, 1);
    lua_getglobal(L, "math"); lua_getfield(L, -1, "randomseed"); lua_pushinteger(L, plat_dice()); lua_pushinteger(L, plat_dice()); lua_call(L, 2, 0); lua_pop(L, 1);
    uint32_t o, l; if (!hap_find(B, BN, "main.lua", &o, &l) || o > BN || l > BN - o) return luaL_error(L, "the app is not complete");
    if (luaL_loadbufferx(L, (const char *)B + o, l, "=app", "t")) return lua_error(L);
    lua_call(L, 0, 0);
    if (lua_getglobal(L, "start") == LUA_TFUNCTION) lua_call(L, 0, 0);
    return 0;
}
static bool call(lua_State *L, const char *fn, int n, float a, float b, bool want)        // a function that isn't there is simply not called
{
    if (lua_getglobal(L, fn) != LUA_TFUNCTION) { lua_pop(L, 1); return false; }
    if (n > 0) lua_pushnumber(L, a);
    if (n > 1) lua_pushnumber(L, b);
    t0 = plat_ms();
    if (lua_pcall(L, n, want, 0)) { leave_ = true; return false; }                          // the reason stays on the stack
    if (!want) return true;
    bool r = lua_toboolean(L, -1); lua_pop(L, 1); return r;
}
/* ---- one app, picture by picture ---- */
static struct { lua_State *L; bool on, back, swallow, was; int lx, ly; uint32_t last, since; char why[120], head[48]; } E;       // why: it had to close, and this is the reason
static void sorry(const char *w)
{
    plat_app_log(w); if (!strncmp(w, "app:", 4)) snprintf(E.why, sizeof E.why, "Line %s", w + 4); else snprintf(E.why, sizeof E.why, "%s", !strcmp(w, "not enough memory") ? "It ran out of memory" : w);
    snprintf(E.head, sizeof E.head, "%s had to close", I.name[0] ? I.name : "The app"); E.since = plat_ms(); E.was = false;
}
static bool sorry_step(void)
{
    dr_cls(0x0B1020); dr_circle(400, 150, 46, 0xF2604D, 255); dr_text("!", 400, 114, 60, 0xFFFFFF, 1, 255); dr_text(E.head, 400, 216, 33, 0xFFFFFF, 1, 255); dr_text(E.why, 400, 264, 17, 0x9AA5BC, 1, 255); dr_rect(320, 330, 160, 56, 28, 0xFFFFFF, 255); dr_text("OK", 400, 344, 22, 0x0B1020, 1, 255);
    touch_state_t t; plat_get_touch(&t); if (E.was && !t.n && plat_ms() - E.since > 400) return false;
    E.was = t.n > 0; return true;
}
const char *app_problem(void) { return E.why[0] ? E.why : NULL; }
size_t app_memory(void) { return used + pics + waves; }
static void finish(void)                       // closes the app. What is left on the stack is the reason it broke
{
    char m[120] = ""; if (!E.L) return;
    if (lua_gettop(E.L) > 0) snprintf(m, sizeof m, "%s", lua_tostring(E.L, -1) ? lua_tostring(E.L, -1) : "Something went wrong");
    dr_flush();                                // the list may still need the pictures and the layer
    snd_clip_stop(NULL); lua_sethook(E.L, NULL, 0, 0); lua_close(E.L); E.L = NULL; free(layer); layer = NULL; if (m[0]) sorry(m);
}
static void begin(const uint8_t *b, size_t n)
{
    B = b; BN = n; used = pics = waves = 0; snd_clip_stop(NULL); leave_ = false; F.n = 0; memset(&E, 0, sizeof E); app_ticks = 0;
    if (!hap_info(b, n, n, &I)) { sorry("The app is not complete. Remove it and install it again."); return; }
    if (I.api > APP_API) { sorry("It needs a newer version of hands OS."); return; }
    snprintf(key, sizeof key, "a.%s", I.id); dr_cls(I.c1 ? I.c1 : 0x0B1020); dr_text(I.name, 400, 214, 40, 0xFFFFFF, 1, 255);
}
static bool setup_done(void)
{
    if (E.L) return true;
    E.L = lua_newstate(mem, NULL); if (!E.L) { sorry("Not enough memory"); return false; }
    lua_sethook(E.L, watch, LUA_MASKCOUNT, HOOK); t0 = plat_ms(); lua_pushcfunction(E.L, setup); if (lua_pcall(E.L, 0, 0, 0)) { finish(); return false; }
    E.last = plat_ms(); return true;
}
static bool step(void)
{
    if (E.why[0]) return sorry_step();
    if (!setup_done()) return sorry_step();
    lua_State *L = E.L; plat_get_touch(&F);
    int x = F.x[0] * 2, y = F.y[0] * 2; bool d = F.n > 0, in = d && x < 84 && y < 84;
    if (!leave_) {
        if (d && !E.on) { E.on = true; E.back = E.swallow = in; E.lx = x; E.ly = y; if (!in) call(L, "down", 2, x, y, false); }
        else if (d) { if (E.swallow) E.back = in; else if (x != E.lx || y != E.ly) { E.lx = x; E.ly = y; call(L, "move", 2, x, y, false); } }
        else if (E.on) { E.on = false; if (E.swallow) { E.swallow = false; if (E.back) { E.back = false; if (!call(L, "back", 0, 0, 0, true)) leave_ = true; } } else call(L, "up", 2, E.lx, E.ly, false); }
    }
    if (!leave_) { uint32_t t = plat_ms(); float dt = (t - E.last) / 1000.f; E.last = t; call(L, "frame", 1, dt > .1f ? .1f : dt, 0, false); }
    if (leave_) { finish(); return E.why[0] ? sorry_step() : false; }
    dr_back(E.back); return true;
}
void app_begin(const uint8_t *b, size_t n) { begin(b, n); dr_flush(); }
bool app_step(void) { bool on = step(); dr_flush(); return on; }          // draws one picture. false: the app is over
void app_play(const uint8_t *b, size_t n) { app_begin(b, n); do plat_present(); while (app_step()); finish(); }
