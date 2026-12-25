// RoboStart: what the screens need from the pins and from the 3D view.
#pragma once
#include "r3d.h"
/* ---- which free pins have something plugged in ---- */
void plat_pins_watch(bool on);               // gentle: only the chip's own weak resistors touch the pins
uint64_t plat_pins_used(uint32_t *rev);      // bit n: something is on GPIO n. rev counts the rounds, 0: nothing measured yet
/* ---- running a part ---- */
typedef struct { bool ok; const char *problem; float cm; bool heard; bool pressed; int presses; } robo_t;
bool plat_part_start(int part);              // PT_...; the pins are off until this, and after plat_part_stop
void plat_part_stop(void);
void plat_part_set(float v);                 // LED: 0..1, servo: 0..180
void plat_part_get(robo_t *o);
enum { G_LED = 5, G_SERVO = 2, G_TRIG = 3, G_ECHO = 4, G_BUTTON = 21 };
/* ---- 3D, drawn away from the screen ---- */
void plat_r3_open(bool on);
bool plat_r3_ready(void); bool plat_r3_failed(void);
bool plat_r3_ask(const r3_t *s);             // false: still busy with the last one
const uint16_t *plat_r3_take(r3_t *made);    // a finished picture and how it was asked for, or NULL
