// Forecast data and the living scene, shared by the screens, the board and the simulator.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "scene.h"
#define WX_HOURS 24
#define WX_DAYS 6
#define WX_PLACES 6
enum { WX_IDLE, WX_LOADING, WX_OK, WX_ERROR };
typedef struct { float t; uint8_t code, day, hour; int8_t today; } wx_hour_t;       // today: which entry of day[] it belongs to
typedef struct { float hi, lo; uint8_t code, rain, wday; int16_t rise, set; } wx_day_t;       // rise, set: minutes after midnight
typedef struct { char name[36], region[48]; float lat, lon; } wx_place_t;
typedef struct {
    uint32_t rev; uint8_t state; bool have; char err[64];
    char place[36]; float t, feels, wind; uint8_t code, day, hum, cloud; int16_t now;        // now: minutes after midnight, there
    int nh, nd; wx_hour_t hour[WX_HOURS]; wx_day_t days[WX_DAYS];
} wx_t;
typedef struct { uint8_t ver, n, sel; wx_place_t p[WX_PLACES]; } wx_places_t;

/* wx.c */
bool wx_parse(const char *json, wx_t *o);
int  wx_parse_places(const char *json, wx_place_t *o, int max);
const char *wx_text(int code, bool day);
int  wx_icon(int code, bool day);                                   // index into the icon strip
void wx_look(look_t *l, int code, bool day, int cloud, float wind, float low_sun, float phase);
float wx_low_sun(int now, int rise, int set);
float wx_moon(time_t t);
void wx_url(char *b, size_t n, const wx_place_t *p);
void wx_search_url(char *b, size_t n, const char *what);

/* implemented by plat_weather.c on the board and by sim/ on a PC */
void plat_wx_get(wx_t *o);
void plat_wx_refresh(void);
void plat_wx_places(wx_places_t *o);
void plat_wx_select(int i);
void plat_wx_add(const wx_place_t *p);
void plat_wx_remove(int i);
void plat_wx_search(const char *what);
int  plat_wx_found(wx_place_t *o, uint32_t *rev);                   // -1 searching, -2 failed, else how many
void plat_scene_run(bool on);
void plat_scene_free(void);                                         // gives the memory for the picture back; it returns when needed
const uint16_t *plat_scene_frame(void);                             // a newly finished picture, or NULL; the one handed out before may now be reused
/* safe to call from the screen side while the picture is being drawn elsewhere */
void scene_ask(const look_t *l, bool now); void scene_ask_spin(float px); void scene_ask_release(void); void scene_asked(void);

/* ambient.c: sounds made up on the spot */
typedef struct { float rain, wind, night, birds, snow, music; int mood; } amb_t;
void amb_set(const amb_t *a);                                       // NULL: fade out
void amb_thunder(float near_);
bool amb_on(void);
void amb_mix(int16_t *stereo, int n, int hz, bool under_music);
