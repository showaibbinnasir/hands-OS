// Finding songs, reading their tags, decoding MP3 and preparing cover art. Plain C, shared by the board and the simulator.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#define BIG_ALLOC(n) heap_caps_aligned_calloc(64, 1, (n), MALLOC_CAP_SPIRAM)
#define BIG_FREE heap_caps_free
#else
#include <stdlib.h>
#define BIG_ALLOC(n) calloc(1, (n))
#define BIG_FREE free
#endif

#define TRACK_MAX 256
typedef struct {
    char path[192], title[72], artist[56];
    uint32_t ms, cover_off, cover_len, audio_off, audio_end;
    uint8_t card;                        // 1: memory card, 0: built-in storage
} track_t;
int  media_scan(const char *dir, uint8_t card, track_t *out, int max);      // looks through sub-folders too
void media_sort(track_t *t, int n);

typedef struct mp3_s mp3_t;
mp3_t *mp3_open(const track_t *t, uint32_t start_ms);
int  mp3_read(mp3_t *m, int16_t *mono, int *hz);    // up to 1152 samples; 0 at the end
void mp3_close(mp3_t *m);

#define BANDS 24
void media_bands(const int16_t *pcm, int hz, uint8_t out[BANDS]);           // 512 samples in, 0..255 per band out

#define COVER_D 236                      // round cover
#define THUMB_D 104
typedef struct {
    uint32_t *round, *thumb;             // ARGB8888
    uint16_t *back;                      // 800x480 RGB565: soft, dark version of the cover
    uint32_t c1, c2, c3;                 // colours taken from the cover
    int track; uint32_t rev;
} cover_t;
bool cover_make(const track_t *t, cover_t *c);      // slow; falls back to drawn artwork
