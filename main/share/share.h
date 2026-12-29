// Share: receives files from a PC on the same Wi-Fi. Plain C on top of ordinary sockets, the same on the board and in the simulator. The conversation is written down in developer/SHARE.md.
// The board can only be found while the app is open, and nothing is written before someone has chosen a place on the screen.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define SH_PORT 45210
#define SH_FILES 200
#define SH_SHOW 4
#define SH_DIR "Received"
enum { SH_OFF, SH_READY, SH_ASK, SH_GET, SH_DONE, SH_FAIL };
typedef struct {
    uint32_t rev; uint8_t state, vol; char pc[40]; int n, at, saved, songs, vids; uint64_t total, got; uint32_t since;      // at: which file is on its way, from 0. since: ms, when this state began
    char name[SH_SHOW][88], now[88], msg[96];              // the first names, the one on its way, and what went wrong
} share_t;
void share_open(const char *name);                         // the name of this board, shown on the PC
void share_close(void);
bool share_is_open(void);
void share_get(share_t *o);
uint32_t share_rev(void);
void share_answer(int vol);                                // VOL_BOARD, VOL_CARD or -1 for no
void share_stop(void);                                     // while receiving. What has arrived completely stays
void share_ready(void);                                    // done looking at the result
uint64_t share_need(int vol, uint64_t total, int n);       // room for that much, with the parts of blocks that stay empty
void share_clean_name(const char *in, char *out, int max); // makes any name safe for the card
/* from plat_share.c or the simulator */
bool plat_share_task(void (*fn)(void));                    // runs it on its own, once and for good
void plat_share_lock(void); void plat_share_unlock(void);
void plat_share_fast(bool on);                             // no naps for the Wi-Fi chip while files arrive
void plat_share_name(char *o, int n);
uint32_t plat_ticks(void);
