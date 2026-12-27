// The App Store while trying the screens on a PC: "downloads" come from the folder STORE (tools/store/dist), at a believable speed. OFFLINE=1: no internet. BADNET=n: every n-th download breaks. FREE_KB, CARD_FREE_KB: see sim_files.c
#include "../../main/apps/store.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
uint32_t sim_now(void); void ui_game_on(void); void sim_game_for(int ms);
uint32_t plat_ticks(void){return sim_now();} bool plat_online(void){return !getenv("OFFLINE");}
static void nap(int ms){uint32_t t=sim_now();while(sim_now()-t<(uint32_t)ms)usleep(200);}
bool plat_fetch(const char*file,uint8_t*out,size_t max,size_t*n,size_t expect,volatile uint8_t*pct,volatile bool*stop){static int k;char p[300];snprintf(p,300,"%s/%s",getenv("STORE")?getenv("STORE"):"../../store/dist",file);printf("GET %s\n",file);nap(150);FILE*f=fopen(p,"rb");if(!f)return false;*n=fread(out,1,max,f);fclose(f);if(pct)for(int i=0;i<=100;i+=5){nap(60);if(stop&&*stop)return false;*pct=i;}if(getenv("BADNET")&&++k%atoi(getenv("BADNET"))==0){if(getenv("DAMAGE"))out[*n/2]^=1;else return false;}return true;}
static struct{void(*fn)(void*);void*a;}q[64];static volatile int h,t;static void*work(void*u){for(;;){if(t!=h){q[t%64].fn(q[t%64].a);t++;}else usleep(500);}return u;}
void plat_net_work(void(*fn)(void*),void*a){static bool on;q[h%64].fn=fn;q[h%64].a=a;__sync_synchronize();h++;if(!on){on=true;pthread_t p;pthread_create(&p,NULL,work,NULL);}}
bool plat_app_start(const char*path,int vol,const char*name){printf("APP %s (%s, vol %d)\n",name,path,vol);ui_game_on();sim_game_for(1200);return true;}
