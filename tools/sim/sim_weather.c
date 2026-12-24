// Stand-ins for the network and the drawing task, so the Weather app can be tried on a PC. WX=code NIGHT=1 OFFLINE=1
#include "../../main/weather/wx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint32_t sim_now(void);
static wx_t W; static uint32_t at, s_at; static wx_places_t P={1,2,0,{{"London","England, United Kingdom",51.5,-.12},{"Dhaka","Dhaka Division, Bangladesh",23.7,90.4}}}; static uint32_t frev; static int nf; static wx_place_t F[8];
static void make(char*b,size_t n){
 int code=getenv("WX")?atoi(getenv("WX")):3,nt=getenv("NIGHT")!=NULL; size_t k=0; float f[24]; int codes[8]={code,code,61,3,2,0,95,71};
 #define A(...) k+=snprintf(b+k,n-k,__VA_ARGS__)
 A("{\"latitude\":51.5,\"longitude\":-0.12,\"generationtime_ms\":0.2,\"utc_offset_seconds\":0,\"timezone\":\"Europe/London\",\"timezone_abbreviation\":\"GMT\",\"elevation\":23.0,\"current_units\":{\"time\":\"iso8601\",\"interval\":\"seconds\",\"temperature_2m\":\"°C\",\"weather_code\":\"wmo code\"},\"current\":{\"time\":\"2026-12-24T%s\",\"interval\":900,\"temperature_2m\":%.1f,\"apparent_temperature\":2.4,\"relative_humidity_2m\":87,\"is_day\":%d,\"weather_code\":%d,\"cloud_cover\":88,\"wind_speed_10m\":14.8},",nt?"21:30":"13:00",nt?-3.6:6.1,!nt,code);
 A("\"hourly_units\":{\"time\":\"iso8601\",\"temperature_2m\":\"°C\"},\"hourly\":{\"time\":["); int h0=nt?21:13; for(int i=0;i<24;i++)A("%s\"2026-12-%dT%02d:00\"",i?",":"",24+(h0+i)/24,(h0+i)%24);
 A("],\"temperature_2m\":["); for(int i=0;i<24;i++)A("%s%.1f",i?",":"",6-i*.45); A("],\"weather_code\":["); for(int i=0;i<24;i++)A("%s%d",i?",":"",codes[i%8]); A("],\"is_day\":["); for(int i=0;i<24;i++){int h=(h0+i)%24;A("%s%d",i?",":"",h>=8&&h<16);} A("]},");
 A("\"daily_units\":{\"time\":\"iso8601\",\"weather_code\":\"wmo code\"},\"daily\":{\"time\":[\"2026-12-24\",\"2026-12-25\",\"2026-12-26\",\"2026-12-27\",\"2026-12-28\",\"2026-12-29\"],\"weather_code\":[%d,61,3,71,2,0],\"temperature_2m_max\":[7.2,8.1,5.5,1.0,3.3,4.9],\"temperature_2m_min\":[2.1,3.0,0.4,-3.2,-1.1,-0.4],\"sunrise\":[",code);
 for(int i=0;i<6;i++)A("%s\"2026-12-%dT08:05\"",i?",":"",24+i); A("],\"sunset\":["); for(int i=0;i<6;i++)A("%s\"2026-12-%dT15:56\"",i?",":"",24+i); A("],\"precipitation_probability_max\":[35,90,null,60,5,0]}}");
}
static void step(void){ if(at&&sim_now()>at){at=0; uint32_t r=W.rev; if(getenv("OFFLINE")){W.state=WX_ERROR;strcpy(W.err,"Connect to Wi-Fi for the forecast");} else {static char b[16384];make(b,sizeof b);if(!wx_parse(b,&W)){puts("PARSE FAILED");exit(1);}strcpy(W.place,P.p[P.sel].name);W.state=WX_OK;} W.rev=r+1;}
 if(s_at&&sim_now()>s_at){s_at=0;frev++;nf=wx_parse_places("{\"results\":[{\"id\":1,\"name\":\"Paris\",\"latitude\":48.85341,\"longitude\":2.3488,\"elevation\":42.0,\"postcodes\":[\"75000\",\"75{}01\"],\"country\":\"France\",\"admin1\":\"Île-de-France\"},{\"id\":2,\"name\":\"Paris\",\"latitude\":33.66,\"longitude\":-95.55,\"country\":\"United States\",\"admin1\":\"Texas\"},{\"id\":3,\"name\":\"São \\\"P\\\"\",\"latitude\":-23.5,\"longitude\":-46.6,\"country\":\"Brasil\"}],\"generationtime_ms\":0.6}",F,8);} }
void plat_wx_get(wx_t*o){static bool f;if(!f){f=true;at=sim_now()+900;W.state=WX_LOADING;}step();*o=W;} void plat_wx_refresh(void){W.state=WX_LOADING;W.rev++;at=sim_now()+900;} void plat_wx_places(wx_places_t*o){*o=P;}
void plat_wx_select(int i){P.sel=i;W.have=false;plat_wx_refresh();} void plat_wx_add(const wx_place_t*p){if(P.n<WX_PLACES)P.p[P.n++]=*p;plat_wx_select(P.n-1);} void plat_wx_remove(int i){memmove(&P.p[i],&P.p[i+1],sizeof P.p[0]*(P.n-1-i));P.n--;if(P.sel>i||P.sel>=P.n)P.sel--;}
void plat_wx_search(const char*w){s_at=sim_now()+700;nf=-1;frev++;} int plat_wx_found(wx_place_t*o,uint32_t*r){step();*r=frev;if(o&&nf>0)memcpy(o,F,sizeof*o*nf);return nf;}
static uint16_t pic[2][384000] __attribute__((aligned(64))); static int k; static bool run_; static uint32_t last;
void plat_scene_run(bool on){run_=on;if(on)scene_init();}
const uint16_t*plat_scene_frame(void){if(!run_||sim_now()-last<33)return NULL;float dt=(sim_now()-last)/1000.f;last=sim_now();scene_asked();scene_step(pic[k],dt);k=!k;return pic[!k];}
