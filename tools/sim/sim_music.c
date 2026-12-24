#include "../../main/music.h"
#include "../../main/plat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static track_t T[TRACK_MAX]; static music_t S={.cur=-1}; static cover_t cv[2]; static int sh; static bool busy2; static uint32_t t0,at,rev; static mp3_t*m; static int16_t pcm[4096]; static int have,hz=44100; static uint32_t dec; extern uint32_t sim_now(void);
static void cover(void){int k=!sh;cover_make(&T[S.cur],&cv[k]);cv[k].rev=++rev;sh=k;}
static void set(int i,bool play){S.cur=i;S.playing=play;S.dur=T[i].ms;strcpy(S.title,T[i].title);strcpy(S.artist,T[i].artist);S.on_card=T[i].card;at=0;t0=sim_now();if(m)mp3_close(m);m=mp3_open(&T[i],0);have=0;dec=0;cover();}
static uint32_t pos(void){uint32_t p=S.playing?at+sim_now()-t0:at;return p;}
void sim_music(void){const char*d=getenv("MUSIC");if(!d)return;S.n=media_scan(d,0,T,TRACK_MAX);media_sort(T,S.n);S.lib++;if(S.n)set(getenv("SONG")?atoi(getenv("SONG")):0,false);}
void plat_music_get(music_t*o){if(S.playing&&pos()>=S.dur)plat_music_next();*o=S;o->pos=pos();}
bool plat_music_track(int i,track_t*o){if(i<0||i>=S.n)return false;*o=T[i];return true;}
void plat_music_play(int i){set(i,true);} void plat_music_toggle(void){if(!S.n)return;at=pos();S.playing=!S.playing;t0=sim_now();}
void plat_music_next(void){if(S.n)set((S.cur+1)%S.n,S.playing);} void plat_music_prev(void){if(S.n)set((S.cur+S.n-1)%S.n,S.playing);}
void plat_music_seek(uint32_t ms){at=ms;t0=sim_now();if(m)mp3_close(m);m=mp3_open(&T[S.cur],ms);dec=(uint64_t)ms*hz/1000;have=0;} void plat_music_volume(int p){printf("volume %d\n",p);}
void plat_music_bands(uint8_t*o){uint32_t want=(uint64_t)pos()*hz/1000;int16_t b[1152];while(m&&dec<want+512){int n=mp3_read(m,b,&hz);if(!n)break;if(have+n>4096){memmove(pcm,pcm+n,(have-n)*2);have-=n;}memcpy(pcm+have,b,n*2);have+=n;dec+=n;}if(have>=512)media_bands(pcm+have-512,hz,o);}
const cover_t*plat_music_cover_take(uint32_t*r){*r=cv[sh].rev;return cv[sh].rev?&cv[sh]:NULL;} void plat_music_cover_release(void){}
