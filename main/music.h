// What the player screens can ask of the music engine. Implemented by plat_music.c on the board and by sim/ on a PC.
#pragma once
#include "media/media.h"
enum { REPEAT_OFF, REPEAT_ALL, REPEAT_ONE };
typedef struct {
    uint32_t lib;                        // changes whenever the list of songs changes
    int n, cur;                          // songs, and the chosen one (-1: none)
    bool playing, scanning, card;
    uint32_t pos, dur;                   // milliseconds
    char title[72], artist[56]; uint8_t on_card;
    char err[64];                        // last problem, empty when fine
} music_t;
void plat_music_get(music_t *o);
bool plat_music_track(int i, track_t *o);
void plat_music_play(int i);
void plat_music_toggle(void);
void plat_music_next(void);
void plat_music_prev(void);
void plat_music_seek(uint32_t ms);
void plat_music_volume(int pct);
void plat_music_bands(uint8_t out[BANDS]);
/* Covers are prepared in the background. take: the newest one, now on screen. release: the one before it has faded out. */
const cover_t *plat_music_cover_take(uint32_t *rev);
void plat_music_cover_release(void);
