// The games: what the screens need to know, and what the speaker needs from them.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#define NGAME 7
typedef struct { const char *name, *line; void (*run)(void); bool sharp; const uint8_t *pic, *pic_end; } game_t;    // sharp: draws all 800x480 pixels
extern const game_t GAME[NGAME];
bool plat_game_start(int i);                    // takes over the screen until the player leaves the game
bool plat_game_running(void);
const char *plat_game_problem(void);            // why it didn't start, or NULL
void plat_work(void (*fn)(void *), void *arg);  // runs slow things away from the screen
/* sound.c: the games' little synthesizer */
void game_snd_run(bool on);
bool game_snd_on(void);
void game_snd_mix(int16_t *stereo, int n, int hz);
/* games.c */
void game_take_back(void);                      // frees what a game left behind
