// volumetric cumulus: density = blobs minus fbm, lit from the upper left, orthographic view
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
static unsigned h3(int x,int y,int z){unsigned n=x*374761393u+y*668265263u+z*2147483647u*7u+1013904223u*z;n=(n^(n>>13))*1274126177u;return n^(n>>16);}
static int TX=0; // wrap in x if >0 at base frequency
static float vn(float x,float y,float z,int wrap){int i=floorf(x),j=floorf(y),k=floorf(z);float f=x-i,g=y-j,h=z-k;f=f*f*(3-2*f);g=g*g*(3-2*g);h=h*h*(3-2*h);float r=0;for(int c=0;c<8;c++){int a=c&1,b=c>>1&1,d=c>>2;int xi=i+a;if(wrap)xi=((xi%wrap)+wrap)%wrap;r+=(a?f:1-f)*(b?g:1-g)*(d?h:1-h)*((h3(xi,j+b,k+d)&0xffff)/65535.f);}return r;}
static float fbm(float x,float y,float z,int wrap){float s=0,a=.5,t=0;for(int o=0;o<6;o++){s+=a*vn(x,y,z,wrap);t+=a;a*=.52;x*=2;y*=2.01;z*=2.03;wrap*=2;}return s/t;}
typedef struct{float x,y,z,r;}B; static B b[80];static int nb; static float seed; static int band; static float W,H,D;
static float dens(float x,float y,float z){ // units: pixels
 float s=0; if(!band){for(int i=0;i<nb;i++){float dx=x-b[i].x,dy=(y-b[i].y),dz=z-b[i].z;float q=1-sqrtf(dx*dx+dy*dy+dz*dz)/b[i].r;if(q>s)s=q;}}
 else{for(int i=0;i<nb;i++){float dx=fabsf(x-b[i].x);if(dx>W/2)dx=W-dx;float dy=y-b[i].y,dz=z-b[i].z;float q=1-sqrtf(dx*dx+dy*dy*1.5f+dz*dz)/b[i].r;if(q>s)s=q;}}
 if(s<=.0f)return 0; float f=band?fbm(x*16/W,y*16/W+seed,z*16/W,16):fbm(x*.036f+seed,y*.036f,z*.036f,0);
 float base=band?1:1/(1+expf((y-H*.84f)*.16f));
 float d=(s*1.25f-(f-.30f)*1.15f)*4.2f*base; float e=fminf(fminf(y,H-y)*.08f, band?9:fminf(x,W-x)*.08f); if(e<1)d*=e; return d>0?(d>1?1:d):0;}
int main(int c,char**v){int w=atoi(v[1]),h=atoi(v[2]);seed=atof(v[3]);band=atoi(v[4]);W=w;H=h;D=h*(band?.9:1.0);srand((int)(seed*100));
 #define R(a,bb) ((a)+((bb)-(a))*(rand()/(float)RAND_MAX))
 if(!band){int n=26;for(int i=0;i<n;i++){float t=R(-1,1),e=1-t*t*.75f;float r=h*R(.16,.30)*(.55f+.55f*e);b[nb++]=(B){w/2+t*w*.36f,h*.70f-e*h*R(0,.34),D/2+R(-.2,.2)*D,r};}}
 else{int n=34;for(int i=0;i<n;i++)b[nb++]=(B){R(0,w),h*R(.38,.66),R(.25,.75)*D,h*R(.24,.42)};}
 unsigned char*o=calloc(w*h*2,1);float lx=-.45,ly=-.80,lz=-.40;
 #pragma omp parallel for schedule(dynamic)
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){float T=1,L=0;for(float z=0;z<D;z+=1.6f){float d=dens(x,y,z);if(d<.01f)continue;float sh=0;for(int k=1;k<9;k++){float t=k*k*.55f+1.5f;sh+=dens(x+lx*t,y+ly*t,z+lz*t)*(k*1.1f+.5f);}
   float li=expf(-sh*.075f)*.66f+expf(-sh*.018f)*.30f+.16f*(1-y/(float)h);float a=1-expf(-d*.17f*1.6f);L+=T*a*li;T*=1-a;if(T<.01f)break;}
  float al=1-T;o[y*w+x]=al>.003f?fminf(255,255*L/al):200;o[w*h+y*w+x]=255*al;}
 FILE*f=fopen(v[5],"wb");fprintf(f,"P5 %d %d 255\n",w,h*2);fwrite(o,1,w*h*2,f);fclose(f);return 0;}
