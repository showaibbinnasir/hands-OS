// The living picture behind the Weather app. Plain C: draws straight into an 800x480 RGB565 buffer.
#pragma once
#include <stdbool.h>
#include <stdint.h>
enum { SK_CLEAR, SK_CLOUDS, SK_RAIN, SK_STORM, SK_SNOW, SK_FOG };
typedef struct {
    uint8_t sky, night;
    float clouds, rain, snow, fog, storm;      // 0..1
    float wind;                                // 0..1
    float low_sun;                             // 0..1: near sunrise or sunset
    float phase;                               // moon: 0 new, 0.5 full
} look_t;
#define SPX 400                                // centre and size of the sun or moon
#define SPY 186
#define SPR 104
bool scene_init(void);                         // slow: unpacks the artwork
void scene_free(void);
void scene_set(const look_t *l, bool at_once);
void scene_spin(float px);                     // finger moved this far across the sphere
void scene_let_go(void);
void scene_step(uint16_t *out, float dt);
int  scene_strikes(float *near_);              // counts lightning strikes, for the thunder
extern uint32_t *wx_icons; extern int wx_icon_n;       // ARGB strip of 52x52 icons
#define WXI 52
