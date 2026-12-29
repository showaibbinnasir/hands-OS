// The video player on a PC: the same code in a thread, pictures unpacked by a small decoder, sound taken at the speed a speaker would. Needs REAL=1 or AGENTS, so that time runs normally.
#include "../../main/video/video.h"
#include "../../main/plat.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER; static void (*go)(void); static int64_t heard, loud; static int shown_;
static void *th(void *u) { go(); return u; }
static uint32_t ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000 + t.tv_nsec / 1000000; }
static void *spk(void *u) { uint32_t next = ms(); int16_t b[1024]; for (;;) { if (vp_snd_on()) { memset(b, 0, sizeof b); vp_snd_mix(b, 512, 44100); heard += 512; for (int i = 0; i < 1024; i += 2) loud += b[i] != 0; } next += 12; int w = next - ms(); if (w > 0) usleep(w * 1000 - 390); else next = ms(); } return u; }
bool plat_vp_task(void (*f)(void)) { go = f; pthread_t p; return !pthread_create(&p, 0, th, 0) && !pthread_create(&p, 0, spk, 0); }
void plat_vp_lock(void) { pthread_mutex_lock(&m); } void plat_vp_unlock(void) { pthread_mutex_unlock(&m); } void plat_vp_sleep(int t) { usleep(t * 1000); }
bool plat_vp_begin(void) { heard = loud = shown_ = 0; return true; } void plat_vp_end(void) { printf("VIDEO closed: %d pictures, %.1f s of sound, %d%% not silent\n", shown_, heard / 44100., heard ? (int)(loud * 100 / heard) : 0); }
void *plat_vp_buf(size_t n) { return calloc(1, n); }
bool pic_small(const uint8_t *f, size_t n, uint16_t *out, int w, int h);
bool plat_vp_jpeg(const uint8_t *in, size_t n, uint16_t *out, size_t size, int w, int h, int *stride) { static uint8_t x[400000]; size_t k; in = avi_tables(in, n, x, sizeof x, &k); *stride = w; shown_++; return pic_small(in, k, out, w, h); }
