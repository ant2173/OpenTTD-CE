#include <string.h>
extern unsigned hp_tile32x8(volatile unsigned char*,const unsigned char*,const unsigned*);
static unsigned char s[5120] __attribute__((aligned(8))),d[5120] __attribute__((aligned(8)));
static unsigned lut[256];
extern unsigned hp_tile565(volatile unsigned char*,const unsigned char*,const unsigned*);
static unsigned short out16[5120] __attribute__((aligned(8)));
int main(void){
 for(unsigned i=0;i<256;i++)lut[i]=(i*253u)|((i>=217&&i<=244)?0x80000000u:0);
 for(unsigned i=0;i<5120;i++){s[i]=i%640+i/640*32;out16[i]=77;}
 if(!(hp_tile565((unsigned char*)out16,s,lut)>>31))return 6;
 for(unsigned i=0;i<5120;i++)if(out16[i]!=(i%640<32?s[i]*253u:77))return 7;
 for(unsigned i=0;i<256;i++)lut[i]=(255-i)|((i>=217&&i<=244)?0x80000000u:0);
 for(unsigned t=0;t<3;t++){
  for(unsigned i=0;i<5120;i++){d[i]=77;s[i]=t==0?((i%640)+(i/640)*32):t==1?255:217;}
  unsigned used=hp_tile32x8(d,s,lut);
  if((used>>31)!=(t!=1))return 1;
  for(unsigned i=0;i<5120;i++)if(d[i]!=(i%640<32?255-s[i]:77))return 2;
 }
 for(unsigned n=0;n<164;n++)for(unsigned x=0;x<8;x++)for(unsigned y=0;y<8;y++){
  for(unsigned i=0;i<180;i++)s[i]=d[i]=i;
  memmove(d+x,d+y,n);
  for(unsigned i=0;i<180;i++)if(d[i]!=(i>=x&&i<x+n?i-x+y:i))return 3;
  memset(d+x,63,n);for(unsigned i=0;i<n;i++)if(d[x+i]!=63)return 4;
  memcpy(d+x,s+y,n);for(unsigned i=0;i<n;i++)if(d[x+i]!=i+y)return 5;
 }
 return 0;
}
