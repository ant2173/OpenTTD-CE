// Compare incremental rotation against a complete redraw, including palette changes.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "src/dirty.h"
int hp_w=320,hp_h=240;
static unsigned char src[320*240],pal[768];
static unsigned short out[320*240];
int main(void){
 for(pocket_light=0;pocket_light<=2;pocket_light++)for(int mode=2;mode<=3;mode++){
  repaint=1;
  for(int i=0;i<768;i++)pal[i]=rand();
  for(int i=0;i<320*240;i++)src[i]=rand();
  for(int frame=0;frame<400;frame++){
   if(frame%3==0)pal[(217+rand()%28)*3+frame%3]^=127;
   int x=rand()%320,y=rand()%240,w=1+rand()%(320-x),h=1+rand()%(240-y);
   for(int i=y;i<y+h;i++)for(int j=x;j<x+w;j++)src[i*320+j]=rand();
   hp_dirty(x,y,w,h);
   convert_tiles(mode,src,pal,(unsigned char*)out,0);
   for(int i=0;i<240;i++)for(int j=0;j<320;j++){
    unsigned char *c=pal+3*src[i*320+j];int at=j*240+i;
    unsigned char rgb[3];
    int peak=c[0];if(c[1]>peak)peak=c[1];if(c[2]>peak)peak=c[2];
    int mult=256+((255-peak)*(255-peak)*(pocket_light==1?5:pocket_light==2?9:0)+512)/1024;
    for(int k=0;k<3;k++){unsigned col=(c[k]*mult+128)/256;rgb[k]=col>255?255:col;}
    c=rgb;
    int v=mode==3?((c[0]>>3)<<11)|((c[1]>>2)<<5)|(c[2]>>3):(c[0]&224)|((c[1]&224)>>3)|(c[2]>>6);
    assert(v==(mode==3?out[at]:((unsigned char*)out)[at]));
   }
  }
 }
 puts("2400 rotated incremental frames OK");
}
