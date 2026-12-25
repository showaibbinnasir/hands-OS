// RoboStart without a board. PLUG="ms:gpio ms:-gpio" plugs wires in and out at those moments; HAND=1 moves a hand; PUSH=1 presses the button.
#include "../../main/robo/robo.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint32_t sim_now(void); static bool w_; static uint32_t r_; static int part_; static uint32_t t0;
void plat_pins_watch(bool on){if(on!=w_)printf("%u watch %d\n",sim_now(),on);w_=on;r_=0;}
uint64_t plat_pins_used(uint32_t*r){uint64_t u=0;const char*p=getenv("PLUG");while(w_&&p&&*p){unsigned t;int g,n;if(sscanf(p,"%u:%d%n",&t,&g,&n)<2)break;p+=n;while(*p==' ')p++;if(sim_now()>=t){if(g<0)u&=~(1ull<<-g);else u|=1ull<<g;}}*r=w_?++r_:0;return u;}
bool plat_part_start(int p){printf("%u start %d\n",sim_now(),p);part_=p;t0=sim_now();return true;} void plat_part_stop(void){if(part_)printf("%u stop\n",sim_now());part_=0;} void plat_part_set(float v){}
void plat_part_get(robo_t*o){*o=(robo_t){.ok=true};if(part_==PT_SONAR&&getenv("HAND")){o->heard=true;o->cm=24+14*sinf(sim_now()/900.f);}if(part_==PT_BUTTON&&getenv("PUSH")){int k=(sim_now()-t0)/500;o->presses=k/2+k%2;o->pressed=k%2;}}
static bool op; static uint16_t pic[2][744*372]; static int k; static bool busy; static r3_t j;
static void both(void(*f)(int)){f(0);f(1);}
void plat_r3_open(bool on){op=on;if(on)r3_load();else r3_free();busy=false;} bool plat_r3_ready(void){return op;} bool plat_r3_failed(void){return false;}
bool plat_r3_ask(const r3_t*s){if(busy||!op)return false;j=*s;r3_draw(&j,pic[k],both);busy=true;return true;}
const uint16_t*plat_r3_take(r3_t*m){if(!busy)return NULL;busy=false;*m=j;k=!k;return pic[!k];}
void plat_tidy(void){printf("%u tidy\n",sim_now());}
