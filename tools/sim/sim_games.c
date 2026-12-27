// Stand-ins for running a game while trying the screens on a PC (tools/sim/games plays the real ones).
#include "../../main/games.h"
#include <stdio.h>
#include <stdlib.h>
uint32_t sim_now(void); void ui_game_on(void); static uint32_t till;
void sim_game_for(int ms){till=sim_now()+ms;}
static void none(void){} void td_run(void)__attribute__((alias("none")));void ttt_run(void)__attribute__((alias("none")));void fighter_run(void)__attribute__((alias("none")));void cricket_run(void)__attribute__((alias("none")));void chess_run(void)__attribute__((alias("none")));void shooter_run(void)__attribute__((alias("none")));void jungle_run(void)__attribute__((alias("none")));
bool plat_game_start(int i){printf("GAME %s\n",GAME[i].name);ui_game_on();till=sim_now()+1200;return true;} bool plat_game_running(void){return sim_now()<till;} const char*plat_game_problem(void){return NULL;}
void plat_work(void(*fn)(void*),void*a){fn(a);}
