// Which faces can be seen at all? Looks at the model from many sides. see in.bin out.mask
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#pragma pack(1)
typedef struct{int16_t p[3];int8_t n[3];uint8_t m;uint16_t t[2];}V;
#define W 2000
#define H 1300
static float z[W*H];static int id[W*H];
int main(int c,char**a){FILE*f=fopen(a[1],"rb");uint32_t h[4];fread(h,4,4,f);V*v=malloc(h[1]*14);fread(v,14,h[1],f);uint16_t*x=malloc(h[2]*6);fread(x,6,h[2],f);int*n=calloc(h[2],4);float*q=malloc(h[1]*12);
 for(int yi=0;yi<40;yi++)for(int ti=-7;ti<=7;ti++){float y=yi*6.28318f/40,t=ti*.19f,ca=cosf(y),sa=sinf(y),ct=cosf(t),st=sinf(t);
  for(uint32_t i=0;i<h[1];i++){float X=v[i].p[0]/256.f-51,Y=v[i].p[1]/256.f-30,Z=v[i].p[2]/256.f+1;float x1=X*ca+Z*sa,z1=Z*ca-X*sa;q[i*3]=W/2+x1*15;q[i*3+1]=H/2+(Y*ct-z1*st)*15;q[i*3+2]=Y*st+z1*ct;}
  for(int i=0;i<W*H;i++)z[i]=-1e9;memset(id,-1,sizeof id);
  for(uint32_t i=0;i<h[2];i++){float*A=q+x[i*3]*3,*B=q+x[i*3+1]*3,*C=q+x[i*3+2]*3;float ar=(B[0]-A[0])*(C[1]-A[1])-(C[0]-A[0])*(B[1]-A[1]);if(ar>=-1e-4f)continue;
   int x0=fmaxf(0,fminf(A[0],fminf(B[0],C[0]))),x1=fminf(W-1,fmaxf(A[0],fmaxf(B[0],C[0]))+1),y0=fmaxf(0,fminf(A[1],fminf(B[1],C[1]))),y1=fminf(H-1,fmaxf(A[1],fmaxf(B[1],C[1]))+1);
   for(int j=y0;j<=y1;j++)for(int k=x0;k<=x1;k++){float px=k+.5f,py=j+.5f,u=((B[0]-px)*(C[1]-py)-(C[0]-px)*(B[1]-py))/ar,w=((C[0]-px)*(A[1]-py)-(A[0]-px)*(C[1]-py))/ar,s=1-u-w;if(u<0||w<0||s<0)continue;float Z=u*A[2]+w*B[2]+s*C[2];if(Z>z[j*W+k]){z[j*W+k]=Z;id[j*W+k]=i;}}}
  for(int i=0;i<W*H;i++)if(id[i]>=0)n[id[i]]++;}
 f=fopen(a[2],"wb");int k=0;for(uint32_t i=0;i<h[2];i++){uint8_t b=n[i]>3;k+=b;fputc(b,f);}printf("%d of %d faces can be seen\n",k,h[2]);}
