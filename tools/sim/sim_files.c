// Two ordinary folders play the board's storage and the memory card. CARD_OUT=ms pulls the card at that moment.
#include "../../main/files/files.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
uint32_t sim_now(void); static bool meas[NVOL];
static bool in(int v){const char*o=getenv("CARD_OUT");if(v==VOL_BOARD)return true;if(o&&sim_now()>(uint32_t)atoi(o))return false;return getenv("CARD")&&!access(getenv("CARD"),F_OK);}
void plat_vol_get(int v,vol_t*o){*o=(vol_t){.ready=in(v),.writable=true,.root=v?getenv("CARD"):getenv("MUSIC")?getenv("MUSIC"):"/tmp/lib",.name=v?"Memory card":"Board storage",.problem=v&&getenv("BADCARD")};if(o->ready&&meas[v]){o->measured=true;o->total=v?31902400512ull:11272192;o->free=v?(getenv("CARD_FREE_KB")?atoi(getenv("CARD_FREE_KB"))*1024ull:24696061952ull):getenv("FREE_KB")?atoi(getenv("FREE_KB"))*1024ull:4093640;}}
bool plat_vol_hold(int v){return in(v);} void plat_vol_let(int v){} void plat_vol_measure(int v){meas[v]=true;} void plat_vol_changed(void){puts("RESCAN");}
