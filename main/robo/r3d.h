// A small 3D engine for one thing: the board you hold, with its pins marked and a part wired to it. Plain C, shared by the board and the simulator.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define NPIN 40
enum { MK_FREE, MK_OWN, MK_POWER, MK_USED, MK_HINT, MK_BAD };                   // how a hole is marked
enum { PT_NONE, PT_LED, PT_SERVO, PT_SONAR, PT_BUTTON };
enum { WR_OFF, WR_NEAR, WR_IN };                                              // a wire: hanging loose, above its hole, plugged in
typedef struct { uint8_t pin, end, state; uint32_t col; } wire_t;            // end: which leg of the part
typedef struct {
    uint16_t w, h; uint8_t round, fine; uint16_t back, page;                 // size, corner radius, smooth edges, colours behind the board and outside the corners
    float yaw, tilt, cx, cy, cz, dist;                                       // the camera: angles, the point it looks at, how far away
    uint8_t mark[NPIN], part, nwire, extra; float px, py; wire_t wire[4];    // extra: show part and wires
} r3_t;
float hole_x(int pin), hole_y(int pin);                                      // millimetres, seen from the back of the board
bool r3_load(void);                                                          // slow: unpacks the skin
void r3_free(void);
bool r3_ready(void);
void r3_draw(const r3_t *s, uint16_t *out, void (*both)(void (*)(int)));     // both: runs a job as 0 and 1 at the same time
bool r3_spot(const r3_t *s, float x, float y, float z, float *sx, float *sy);    // where a point of the board is on the picture; false: seen from its other side
float r3_fit(const r3_t *s, float w, float h);                               // how far away to see w x h millimetres
