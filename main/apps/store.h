// The App Store: the list on GitHub, downloads, and what is installed on the board and on the memory card.
#pragma once
#include "apps.h"
#define STORE_URL "https://raw.githubusercontent.com/showaibbinnasir/hands-OS/main/store/dist/"
#define CAT_MAX 100
#define INST_MAX 40
#define JOBS 6
#define SHOT_W 480
#define SHOT_H 288
#define CARD_W 168
#define CARD_H 96
typedef struct { app_info_t i; uint32_t size; uint8_t sha[32], shots; char about[360]; } cat_t;
typedef struct { app_info_t i; uint8_t vol; uint32_t size, cover_at, cover_n; char path[72]; uint32_t *icon, *card; } inst_t;      // icon: 96x96, card: CARD_W x CARD_H, games only
enum { ST_NONE, ST_LOADING, ST_READY, ST_OFFLINE, ST_FAILED };
enum { J_FREE, J_WAIT, J_GET, J_SAVE, J_DONE, J_FAIL };
typedef struct { volatile uint8_t state, pct; volatile bool stop; uint8_t vol; bool update; char msg[96]; cat_t c; } job_t_;

/* All of these are called by the screens, from one task */
extern cat_t *st_cat; extern int st_ncat, st_state; extern uint32_t *st_icons; extern int st_icons_w;       // the list; icons: one row of 96x96 pictures in the same order
extern inst_t *st_inst; extern int st_ninst; extern uint32_t st_rev;       // st_rev: goes up when any of it has changed
extern job_t_ st_job[JOBS]; extern uint16_t *st_shot[2]; extern bool st_scanned;
void store_tick(void);                             // several times a second: takes over what the workers have finished
void store_free_old(void);                         // the screens no longer use the pictures from before the change
void store_refresh(bool now);                      // looks for the list again if it is old
void store_watch(void);                            // the same in the background: only the list, without its pictures
const cat_t *store_newer(const inst_t *i);         // the newer version in the store, or NULL
void store_scan(void);                             // looks which apps are there
bool store_install(const cat_t *c, int vol, bool update);
job_t_ *store_job(const char *id);
void store_remove(const inst_t *i);
void store_want_shots(const cat_t *c);             // NULL: not needed any more
const inst_t *store_find(const char *id);
uint32_t store_need(const cat_t *c, int vol);      // how much room it takes there

/* implemented by plat_store.c on the board, and by the simulator */
bool plat_fetch(const char *file, uint8_t *out, size_t max, size_t *n, size_t expect, volatile uint8_t *pct, volatile bool *stop);
bool plat_online(void);
void plat_net_work(void (*fn)(void *), void *arg); // like plat_work, but these may take long and use the network
uint32_t plat_ticks(void);
