/* Compare every output pixel against a full palette conversion. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "src/dirty.h"
int hp_w,hp_h;
static unsigned char image[800*480],pal[768];
static unsigned short screen[800*480],dib[800*480];
static unsigned rng=1586;
static int rnd(unsigned n){rng=rng*1664525+1013904223;return (rng>>8)%n;}
int main(void){
 int sizes[][2]={{640,240},{640,480},{800,480}};
 for(int k=0;k<3;k++)for(int mode=1;mode<=3;mode++){
  hp_w=sizes[k][0];hp_h=sizes[k][1];repaint=1;
  for(int i=0;i<768;i++)pal[i]=rnd(256);
  for(int i=0;i<hp_w*hp_h;i++)image[i]=rnd(256);
  for(int f=0;f<140;f++){
   if(f%2==0)pal[(217+rnd(28))*3+rnd(3)]+=73;
   if(f%33==31)pal[rnd(200)*3]+=118;
   int n=f%11==0?0:rnd(15)+1;
   for(int i=0;i<n;i++){
    int x=rnd(hp_w+96)-48,y=rnd(hp_h+48)-24,w=1+rnd(151),h=1+rnd(45);
    hp_dirty(x,y,w,h);
    for(int a=y;a<y+h;a++)for(int b=x;b<x+w;b++)
     if(a>=0&&a<hp_h&&b>=0&&b<hp_w)image[a*hp_w+b]=rnd(256);
   }
   convert_tiles(mode,image,pal,(unsigned char*)(mode==1?screen:dib),0);
   if(mode!=1){
    assert(count_regions<=4);
    for(int j=0;j<count_regions;j++){
     Region r=regions[j];assert(r.r*32<=hp_w&&r.b*8<=hp_h);
     for(int a=r.t*8;a<r.b*8;a++){
      int bytes=mode==2?1:2;
      memcpy((char*)screen+(a*hp_w+r.l*32)*bytes,(char*)dib+((hp_h-1-a)*hp_w+r.l*32)*bytes,(r.r-r.l)*32*bytes);
     }
    }
   }
   for(int i=0;i<hp_w*hp_h;i++){
    unsigned char*p=pal+image[i]*3;
    if(mode==2)assert(((unsigned char*)screen)[i]==((p[0]&224)|((p[1]>>3)&28)|(p[2]>>6)));
    else assert(screen[i]==(((p[0]&248)<<8)|((p[1]&252)<<3)|(p[2]>>3)));
   }
  }
  printf("OK %d x %d mode %d\n",hp_w,hp_h,mode);
 }
}
