#include "../../main/ui/ui.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static uint16_t fb[800*480]; static uint32_t now; int sim_tx,sim_ty,sim_td;
#define tx sim_tx
#define ty sim_ty
#define td sim_td
extern void sim_ir(int); extern void sim_two(bool,int,int);
static long px_frame,px_max; static int slow;
static wifi_info_t W={.rev=1,.state=NET_ON}; static bt_info_t B={.rev=1}; static upd_info_t U; static plat_ev_t q[8]; static int qn;
static uint32_t conn_at,scan_at,bs_at,upd_at; static char pass[70]; static int bl=-1; static char savedn[33];
static void aps(void){const char*n[]={"Home 2.4","Showaib Studio","BT-FQ7C9N","VM2938475","SKYX7Q2P","Guest","TP-Link_8A2C"};int r[]={-48,-57,-66,-71,-78,-80,-86};W.n=7;for(int i=0;i<7;i++){strcpy(W.ap[i].ssid,n[i]);W.ap[i].rssi=r[i];W.ap[i].secure=i!=5;W.ap[i].saved=!strcmp(n[i],savedn);}}
void plat_cfg_save(void){} void plat_brightness(int p){bl=p;} void plat_restart(void){puts("RESTART");}
static int have_time=1; static struct tm TT={.tm_hour=22,.tm_min=41,.tm_wday=3,.tm_mday=23,.tm_mon=11};
bool plat_time(struct tm*o){*o=TT;return have_time;}
void plat_wifi_get(wifi_info_t*o){if(getenv("WIFI")&&!W.ip[0]){W.state=NET_CONNECTED;strcpy(W.ssid,"Home");strcpy(W.ip,"192.168.1.23");W.rssi=-52;W.rev++;}*o=W;} void plat_wifi_enable(bool on){W.state=on?NET_ON:NET_OFF;W.rev++;if(!on)W.n=0;else plat_wifi_scan();cfg.wifi_on=on;}
void plat_wifi_scan(void){W.scanning=1;W.rev++;scan_at=now+1200;}
void plat_wifi_connect(const char*s,const char*p){strcpy(W.ssid,s);strcpy(pass,p?p:"password1");W.state=NET_CONNECTING;W.rev++;conn_at=now+1500;}
void plat_wifi_disconnect(void){W.state=NET_ON;W.rev++;conn_at=0;} void plat_wifi_forget(const char*s){savedn[0]=0;aps();W.rev++;}
void plat_bt_get(bt_info_t*o){*o=B;} void plat_bt_enable(bool on){B.state=on?NET_ON:NET_OFF;B.rev++;if(on)plat_bt_scan();}
void plat_bt_scan(void){B.scanning=1;B.rev++;bs_at=now+1000;} void plat_bt_connect(const bt_dev_t*d){for(int i=0;i<B.n;i++)if(!strcmp(B.dev[i].name,d->name)){B.dev[i].busy=1;}B.rev++;q[qn++]=(plat_ev_t){.type=EV_BT_CONFIRM,.num=48213,.who="Galaxy Watch6"};}
void plat_bt_disconnect(const bt_dev_t*d){} void plat_bt_forget(const bt_dev_t*d){} void plat_bt_confirm(bool ok){for(int i=0;i<B.n;i++)if(B.dev[i].busy){B.dev[i].busy=0;B.dev[i].paired=B.dev[i].connected=ok;if(ok){plat_ev_t e={.type=EV_BT_OK};strcpy(e.who,B.dev[i].name);q[qn++]=e;}}B.rev++;} void plat_bt_passkey(uint32_t k){}
void plat_sys_get(sys_info_t*o){*o=(sys_info_t){"v6.1.1","ESP32-P4 v3.1","24 Dec 2026","2.12.0",18342,32,4000};}
void plat_upd_get(upd_info_t*o){*o=U;} void plat_upd_check(void){U.state=UPD_CHECKING;upd_at=now+1000;} void plat_upd_install(void){}
bool plat_poll(plat_ev_t*e){if(!qn)return false;*e=q[0];memmove(q,q+1,sizeof q-sizeof*q);qn--;return true;}
static void world(void){
 if(scan_at&&now>scan_at){scan_at=0;W.scanning=0;aps();W.rev++;}
 if(conn_at&&now>conn_at){conn_at=0;plat_ev_t e={0};strcpy(e.who,W.ssid);if(!strcmp(pass,"wwwwwwww")){W.state=NET_ON;e.type=EV_WIFI_FAIL;strcpy(e.msg,"The password isn't right. Check it and try again.");}else{W.state=NET_CONNECTED;strcpy(W.ip,"192.168.1.42");W.rssi=-52;e.type=EV_WIFI_OK;strcpy(savedn,W.ssid);aps();}W.rev++;q[qn++]=e;}
 if(bs_at&&now>bs_at){bs_at=0;B.scanning=0;B.n=4;const char*n[]={"Galaxy Watch6","MX Master 3S","Keychron K3","Mi Band 8"};int k[]={BTK_WATCH,BTK_MOUSE,BTK_KEYBOARD,BTK_SENSOR};for(int i=0;i<4;i++){strcpy(B.dev[i].name,n[i]);B.dev[i].kind=k[i];}B.rev++;}
 if(upd_at&&now>upd_at){upd_at=0;U.state=UPD_ERROR;strcpy(U.msg,"No update server is set up yet.");}
 if(getenv("UPDATE")&&now>8000&&U.state==UPD_IDLE){U.state=UPD_AVAILABLE;strcpy(U.ver,"9.9.9");strcpy(U.msg,"Adds automatic update checks.");plat_ev_t e={.type=EV_UPDATE,.who="9.9.9"};strcpy(e.msg,U.msg);q[qn++]=e;}
}
static void flush(lv_display_t*d,const lv_area_t*a,uint8_t*p){int w=lv_area_get_width(a);uint16_t*s=(uint16_t*)p;for(int y=a->y1;y<=a->y2;y++){memcpy(fb+y*800+a->x1,s,w*2);s+=w;}px_frame+=lv_area_get_size(a);lv_display_flush_ready(d);}
static void rd(lv_indev_t*i,lv_indev_data_t*d){d->point.x=tx;d->point.y=ty;d->state=td?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;}
static uint32_t tick(void){return now;}
uint32_t sim_now(void){return now;}
extern void sim_agents(void);
static void run(int ms){for(int t=0;t<ms;t+=16){now+=16;world();sim_agents();px_frame=0;lv_timer_handler();if(px_frame>px_max)px_max=px_frame;}}
static void shot(const char*n){char f[200];snprintf(f,200,"out/%s.ppm",n);FILE*o=fopen(f,"wb");fprintf(o,"P6 800 480 255\n");for(int i=0;i<800*480;i++){uint16_t c=fb[i];uint8_t b[3]={(c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31};fwrite(b,1,3,o);}fclose(o);}
static void tapat(int x,int y){tx=x;ty=y;td=1;run(64);td=0;run(48);}
static void dragto(int x0,int y0,int x1,int y1,int ms,int rel){tx=x0;ty=y0;td=1;run(32);for(int t=0;t<ms;t+=16){tx=x0+(x1-x0)*t/ms;ty=y0+(y1-y0)*t/ms;run(16);}if(rel){td=0;run(16);}}
int main(int c,char**v){
 lv_init();lv_tick_set_cb(tick);lv_display_t*d=lv_display_create(800,480);static uint8_t b[800*50*2]__attribute__((aligned(64)));lv_display_set_buffers(d,b,NULL,sizeof b,LV_DISPLAY_RENDER_MODE_PARTIAL);lv_display_set_flush_cb(d,flush);
 lv_indev_t*i=lv_indev_create();lv_indev_set_type(i,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(i,rd);
 extern void sim_music(void);sim_music();art_load_boot();ui_init();art_load_all();ui_loading_done();
 char s[4096];FILE*f=fopen(c>1?v[1]:"script.txt","r");
 while(fgets(s,sizeof s,f)){char op[20],a[64];int p[5]={0};
  if(s[0]=='#'||s[0]=='\n')continue; sscanf(s,"%19s",op);
  if(!strcmp(op,"run")){sscanf(s,"%*s %d",p);run(p[0]);}
  else if(!strcmp(op,"shot")){sscanf(s,"%*s %63s",a);shot(a);}
  else if(!strcmp(op,"tap")){sscanf(s,"%*s %d %d",p,p+1);tapat(p[0],p[1]);}
  else if(!strcmp(op,"drag")){sscanf(s,"%*s %d %d %d %d %d",p,p+1,p+2,p+3,p+4);dragto(p[0],p[1],p[2],p[3],p[4],1);}
  else if(!strcmp(op,"hold")){sscanf(s,"%*s %d %d %d %d %d",p,p+1,p+2,p+3,p+4);dragto(p[0],p[1],p[2],p[3],p[4],0);}
  else if(!strcmp(op,"up")){td=0;run(16);}
  else if(!strcmp(op,"cfg")){int k,x;sscanf(s,"%*s %d %d",&k,&x);((uint8_t*)&cfg)[k]=x;ui_refresh_all();}
  else if(!strcmp(op,"ir")){sscanf(s,"%*s %d",p);sim_ir(p[0]);run(64);}
  else if(!strcmp(op,"two")){sscanf(s,"%*s %d %d",p,p+1);sim_two(1,p[0],p[1]);run(32);}
  else if(!strcmp(op,"one")){sim_two(0,0,0);run(32);}
  else if(!strcmp(op,"max")){printf("peak px/frame %ld\n",px_max);px_max=0;}
 }
 lv_mem_monitor_t m;printf("end ok\n");return 0;}
