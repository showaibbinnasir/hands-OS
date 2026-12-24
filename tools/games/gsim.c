// Plays the games on a PC: ./gsim <game> <script>. Script lines: tap x y | hold x y ms | wait ms | shot name   (400x240 coordinates). At the end of the script it stops, "quit" expects the game to return.
#include "../../main/games/names.h"
#include "../../main/games/platform.h"
#include "../../main/games/gfx.h"
#include "../../main/games.h"
#include <setjmp.h>
static uint32_t now; static jmp_buf out; static FILE *f; static int tx, ty, twox=-1, twoy; static uint32_t until, next; static bool sharp; static uint16_t *b[2]; uint16_t *g_scr; volatile int g_selftest_req; static long frames; static int want_quit;
void *game_fast(size_t n, unsigned c){return malloc(n);} uint32_t esp_random(void){static uint32_t s=7;s^=s<<13;s^=s>>17;s^=s<<5;return s;}
uint32_t plat_ms(void){return now;} uint32_t plat_us(void){return now*1000;} void plat_dual(void(*fn)(int)){fn(0);fn(1);}
static struct{char k[20];void*d;size_t n;}sv[20];static int ns;
bool plat_load(const char*k,void*d,size_t n){for(int i=0;i<ns;i++)if(!strcmp(sv[i].k,k)&&sv[i].n==n){memcpy(d,sv[i].d,n);return true;}return false;}
void plat_save(const char*k,const void*d,size_t n){int i;for(i=0;i<ns;i++)if(!strcmp(sv[i].k,k))break;if(i==ns){ns++;strcpy(sv[i].k,k);}else free(sv[i].d);sv[i].d=malloc(n);sv[i].n=n;memcpy(sv[i].d,d,n);if(strlen(k)>15)puts("KEY TOO LONG");}
static int vol=60;void snd_set_volume(int v){vol=v;}int snd_get_volume(void){return vol;} bool plat_doom_available(void){return false;}void plat_launch_doom(void){}
void plat_set_hires(bool on){sharp=on;gfx_set_scale(on?2:1);g_scr=b[0];}
static void shot(const char*n){char p[200];snprintf(p,200,"out/%s.ppm",n);FILE*o=fopen(p,"wb");fprintf(o,"P6 %d %d 255\n",g_gw,g_gh);for(int i=0;i<g_gw*g_gh;i++){uint16_t c=g_scr[i];uint8_t q[3]={(c>>11)*255/31,(c>>5&63)*255/63,(c&31)*255/31};fwrite(q,1,3,o);}fclose(o);}
void plat_present(void){frames++;
 while(now>=next){char l[100],op[20],a[60];int x=0,y=0,ms=0;if(!fgets(l,100,f)){if(want_quit)puts("DID NOT QUIT");longjmp(out,1);}if(sscanf(l,"%19s",op)!=1)continue;
  if(!strcmp(op,"tap")){sscanf(l,"%*s %d %d",&tx,&ty);until=now+80;next=now+250;}else if(!strcmp(op,"hold")){sscanf(l,"%*s %d %d %d",&tx,&ty,&ms);until=now+ms;next=now+ms+100;}
  else if(!strcmp(op,"wait")){sscanf(l,"%*s %d",&ms);next=now+ms;}else if(!strcmp(op,"shot")){sscanf(l,"%*s %59s",a);shot(a);}else if(!strcmp(op,"quit")){want_quit=1;next=now+3000;}}
 now+=16;g_scr=g_scr==b[0]?b[1]:b[0];}
void plat_get_touch(touch_state_t*t){t->n=0;if(now<until){t->n=1;t->x[0]=tx;t->y[0]=ty;}}
int main(int c,char**v){int g=atoi(v[1]);b[0]=calloc(800*480,2);b[1]=calloc(800*480,2);
 for(int i=2;i<c;i++){f=fopen(v[i],"r");next=now+100;want_quit=0;sharp=!GAME[g].sharp;plat_set_hires(GAME[g].sharp);game_snd_run(true);if(!setjmp(out)){GAME[g].run();printf("%s: %s quit cleanly after %ld frames\n",GAME[g].name,v[i],frames);}else printf("%s: %s script over, %ld frames\n",GAME[g].name,v[i],frames);game_snd_run(false);game_take_back();
  int16_t s[1024]={0};for(int k=0;k<100;k++){memset(s,0,sizeof s);game_snd_mix(s,512,44100);}}return 0;}
