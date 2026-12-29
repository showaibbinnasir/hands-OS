// Videos: finding them, reading AVI files with Motion JPEG pictures, and playing them in step with their sound. Plain C, the same on the board and in the simulator.
// The board's chip unpacks JPEG pictures in hardware, but not the kinds inside MP4 files. handsDeveloper turns every other video into this kind while sending it with Share.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- avi.c: one file ---- */
typedef struct { int w, h; uint32_t us, frames, ms; int hz, ch, bits; } avi_info_t;       // us: how long one picture stays. hz 0: no sound that can be played
typedef struct avi_s avi_t;
enum { AVI_END, AVI_PIC, AVI_SND };
avi_t *avi_open(const char *path, avi_info_t *o, const char **why);     // NULL: why says what is wrong
int  avi_next(avi_t *a, uint8_t **b, size_t *n);                        // b stays valid until the next call
uint32_t avi_at(avi_t *a);                                              // number of the picture that avi_next gives next
bool avi_seek(avi_t *a, uint32_t frame);
void avi_close(avi_t *a);
const uint8_t *avi_tables(const uint8_t *p, size_t n, uint8_t *room, size_t max, size_t *m);       // some cameras leave out a part that every picture has in common

/* ---- list.c: what is there ---- */
#define VID_MAX 200
#define VT_W 228
#define VT_H 128
typedef struct { char path[200], name[96]; uint32_t ms, size, when; uint16_t w, h; uint8_t vol; bool ok; uint16_t *thumb; } vid_t;      // ok: this board can play it. thumb: VT_W x VT_H
extern vid_t *vids; extern volatile int vid_n; extern volatile uint32_t vid_rev; extern volatile bool vid_busy;
void vid_look(void);                                                    // slow: call from a worker. Reads folders first, then makes the small pictures
void vid_look_stop(void);
int  vid_find(const char *path);

/* ---- player.c ---- */
typedef struct { bool on, playing, waiting, ended; uint32_t pos, dur; int w, h; char err[180]; } vp_t;       // waiting: opening, or the card is slow
void vp_open(const char *path, uint32_t ms); void vp_close(void); void vp_lost(const char *why);
void vp_get(vp_t *o); bool vp_on_card(const char *root);
void vp_play(bool on); void vp_seek(uint32_t ms);
const uint16_t *vp_take(int *w, int *h, int *stride, uint32_t *rev);    // the newest picture; the one before it is given back
bool vp_snd_on(void);
void vp_snd_mix(int16_t *stereo, int n, int hz);                       // called by whoever feeds the speaker

/* from plat_video.c or the simulator */
bool plat_vp_task(void (*fn)(void)); void plat_vp_lock(void); uint32_t plat_ticks(void); void plat_vp_unlock(void); void plat_vp_sleep(int ms);
bool plat_vp_begin(void); void plat_vp_end(void);
void *plat_vp_buf(size_t n);                                           // for pictures
bool plat_vp_jpeg(const uint8_t *in, size_t n, uint16_t *out, size_t size, int w, int h, int *stride);
