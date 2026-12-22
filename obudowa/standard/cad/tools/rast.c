// prosty rasteryzator z-buffer: wejście: N trójkątów (9 float xyz ekranowe) + kolor RGB (3 float 0..1); wyjście: obraz RGB8 i z-bufor
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
int main(int argc,char**argv){int W=atoi(argv[1]),H=atoi(argv[2]);FILE*f=fopen(argv[3],"rb");int n;fread(&n,4,1,f);
 float*T=malloc(n*9*4),*C=malloc(n*3*4);fread(T,4,n*9,f);fread(C,4,n*3,f);fclose(f);
 float*Z=malloc(W*H*4);unsigned char*I=malloc(W*H*3);for(int i=0;i<W*H;i++){Z[i]=1e30f;I[3*i]=I[3*i+1]=I[3*i+2]=255;}
 for(int k=0;k<n;k++){float*t=T+9*k;float x0=t[0],y0=t[1],z0=t[2],x1=t[3],y1=t[4],z1=t[5],x2=t[6],y2=t[7],z2=t[8];
  float d=(y1-y2)*(x0-x2)+(x2-x1)*(y0-y2);if(fabsf(d)<1e-9f)continue;
  int ax=(int)floorf(fminf(x0,fminf(x1,x2))),bx=(int)ceilf(fmaxf(x0,fmaxf(x1,x2))),ay=(int)floorf(fminf(y0,fminf(y1,y2))),by=(int)ceilf(fmaxf(y0,fmaxf(y1,y2)));
  if(ax<0)ax=0;if(ay<0)ay=0;if(bx>W-1)bx=W-1;if(by>H-1)by=H-1;
  unsigned char r=(unsigned char)(fminf(1,fmaxf(0,C[3*k]))*255),g=(unsigned char)(fminf(1,fmaxf(0,C[3*k+1]))*255),b=(unsigned char)(fminf(1,fmaxf(0,C[3*k+2]))*255);
  for(int y=ay;y<=by;y++)for(int x=ax;x<=bx;x++){float px=x+.5f,py=y+.5f;float w0=((y1-y2)*(px-x2)+(x2-x1)*(py-y2))/d,w1=((y2-y0)*(px-x2)+(x0-x2)*(py-y2))/d,w2=1-w0-w1;
   if(w0<-1e-5f||w1<-1e-5f||w2<-1e-5f)continue;float z=w0*z0+w1*z1+w2*z2;int i=y*W+x;if(z<Z[i]){Z[i]=z;I[3*i]=r;I[3*i+1]=g;I[3*i+2]=b;}}}
 FILE*o=fopen(argv[4],"wb");fwrite(I,1,W*H*3,o);fclose(o);FILE*oz=fopen(argv[5],"wb");fwrite(Z,4,W*H,oz);fclose(oz);return 0;}
