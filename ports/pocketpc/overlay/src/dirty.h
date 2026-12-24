/* Indexed renderer to ARM display. One bit per 32x8 region.
 * The 16 upper bits tag pairs of animated palette indices per tile. */
extern int hp_w,hp_h;
static unsigned pending[60], cycling[60], colors[256];
static int repaint=1;
/* A single gain for the three channels keeps the hue of dark terrain.
   Only 256 palette entries are transformed, never the framebuffer. */
int pocket_light=1;
static void light_color(const unsigned char *p,unsigned char *q){
 unsigned v=p[0]>p[1]?p[0]:p[1];if(p[2]>v)v=p[2];
 unsigned d=255-v;
 unsigned gain=256+((d*d*(pocket_light==1?5:9)+512)>>10);
 if(!pocket_light)gain=256;
 for(int k=0;k<3;k++){
  unsigned c=(p[k]*gain+128)>>8;
  q[k]=c>255?255:c;
 }
}
void pocket_light_next(void){pocket_light=(pocket_light+1)%3;repaint=1;}

void hp_dirty(int x,int y,int w,int h){
    if(w<=0||h<=0||x>=hp_w||y>=hp_h||x<=-w||y<=-h)return;
    int r=w>hp_w-x?hp_w:x+w,b=h>hp_h-y?hp_h:y+h;
    if(x<0)x=0;
    if(y<0)y=0;
    unsigned bits=(1u<<((r+31)>>5))-(1u<<(x>>5));
    for(int i=y>>3;i<((b+7)>>3);++i)pending[i]|=bits;
}
static unsigned short tags[60][25];
static unsigned left_tile,top_tile,right_tile,bottom_tile,area,converted;
typedef struct {unsigned l,t,r,b;} Region;
static Region regions[4];
static unsigned count_regions;
static inline unsigned rectsize(Region r){return (r.r-r.l)*(r.b-r.t);}
static inline Region bound(Region a,Region b){
 if(a.l>b.l)a.l=b.l;if(a.t>b.t)a.t=b.t;if(a.r<b.r)a.r=b.r;if(a.b<b.b)a.b=b.b;
 return a;
}
/* Split distant runs only if the gap costs more than the extra GDI call.
   All coordinates are in 32x8 tiles. */
static unsigned rowmask[60];
static void plan(void){
 count_regions=area=0;
 if(!right_tile)return;
 Region all={left_tile,top_tile,right_tile,bottom_tile};
 area=rectsize(all);regions[0]=all;count_regions=1;
 if(area<40||converted*2>=area)return;
 unsigned n=0;
 for(unsigned y=all.t;y<all.b;y++){
  unsigned m=rowmask[y],x=0;
  while(m){
   while(!(m&1)){x++;m>>=1;}
   Region r={x,y,x,y+1};
   do{x++;m>>=1;}while(m&1);
   r.r=x;
   unsigned cost=~0u,best=0;
   for(unsigned i=0;i<n;i++){
    unsigned c=rectsize(bound(regions[i],r))-rectsize(regions[i]);
    if(c<cost){best=i;cost=c;}
   }
   if(n<4&&cost>rectsize(r)+10)regions[n++]=r;
   else regions[best]=bound(regions[best],r);
  }
 }
 unsigned size=0;for(unsigned i=0;i<n;i++)size+=rectsize(regions[i]);
 if(size+16*(n-1)<area*3/4){area=size;count_regions=n;}
 else regions[0]=all;
}
/* 0 host reference, 1 GX linear RGB565, 2 RGB332 DIB, 3 RGB565 DIB. */
static int plan_tiles(int mode,const unsigned char*pal,const unsigned char*map){
 unsigned changes=0,any=0;
 left_tile=hp_w/32;top_tile=hp_h/8;right_tile=bottom_tile=converted=0;
 area=count_regions=0;
 for(unsigned i=0;i<256;i++){
  const unsigned char*p=pal+3*i;
  unsigned char lit[3];
  if(mode && pocket_light){light_color(p,lit);p=lit;}
  unsigned c=(p[0]&224)|((p[1]>>3)&28)|(p[2]>>6);
  if(mode&1)c=((p[0]&248)<<8)|((p[1]&252)<<3)|(p[2]>>3);
  else if(map)c=map[c];
  if(i>=217&&i<=244)c|=65536u<<((i-217)>>1);
  if(c!=colors[i]){if(c>>16)changes|=c>>16;else repaint=1;colors[i]=c;}
 }
 const unsigned full=(1u<<(hp_w>>5))-1;
 for(int y=0;y<hp_h/8;y++){
  unsigned m=repaint?full:pending[y];
  if(!repaint&&changes&&cycling[y]){
   unsigned c=cycling[y]&~m;
   for(unsigned x=0;c;x++,c>>=1)if((c&1)&&(changes&tags[y][x]))m|=1u<<x;
  }
  rowmask[y]=m;any|=m;
 }
 return any!=0;
}
#if defined(__arm__)
extern unsigned arm_tile(const unsigned char*,volatile unsigned*,int,int,const unsigned*);
#define rgbtile(s,d,step,pitch) arm_tile(s,d,step,pitch,colors)
#else
static inline unsigned rgbtile(const unsigned char*s,volatile unsigned *d,int step,int pitch){
 unsigned used=0;
 for(int y=0;y<8;y++){
  for(int j=0;j<32;j+=8){
   unsigned a=colors[s[j]],b=colors[s[j+1]],c=colors[s[j+2]],e=colors[s[j+3]];
   unsigned f=colors[s[j+4]],g=colors[s[j+5]],h=colors[s[j+6]],k=colors[s[j+7]];
   used|=a|b|c|e|f|g|h|k;
   d[j/2]=(a&65535)|(b<<16);
   d[j/2+1]=(c&65535)|(e<<16);
   d[j/2+2]=(f&65535)|(g<<16);
   d[j/2+3]=(h&65535)|(k<<16);
  }
  if(y!=7){s+=pitch;d+=step;}
 }
 return used>>16;
}
#endif
static void draw_tiles(int mode,const unsigned char*src,volatile unsigned char*dst){
 int pitch=hp_w,step=mode==1?(pitch>>1):-(pitch>>1);
 for(unsigned y=0;y<hp_h/8;y++){
  unsigned m=rowmask[y];pending[y]=0;
  if(!m)continue;
  if(y<top_tile)top_tile=y;bottom_tile=y+1;
  unsigned offset=y*8*pitch;
  unsigned pos=mode==1?offset:(hp_h-1-y*8)*pitch;
  for(unsigned x=0;m;x++,m>>=1){
   if(!(m&1))continue;
   if(x<left_tile)left_tile=x;
   if(x>=right_tile)right_tile=x+1;
   converted++;
   const unsigned char*s=src+offset+x*32;
   unsigned used=0;
   if(mode==3||mode==2){
    // Landscape (x,y) becomes DIB row x, column y. Store adjacent pixels in pairs.
    for(unsigned col=0;col<32;col++){
     const unsigned char *q=s+col;
     unsigned at=(x*32+col)*240+y*8;
     for(unsigned j=0;j<8;j+=2){
      unsigned a=colors[q[j*320]],b=colors[q[j*320+320]];
      used|=a|b;
      if(mode==3)*(volatile unsigned*)(dst+2*(at+j))=(a&65535)|(b<<16);
      else *(volatile unsigned short*)(dst+at+j)=(a&255)|(b<<8);
     }
    }
    used>>=16;
   }else if(mode&1)used=rgbtile(s,(volatile unsigned*)(dst+2*(pos+x*32)),step,pitch);
   else{
    for(int z=0;z<8;z++){
     unsigned p=mode==2?pos-z*pitch:offset+z*pitch;
     volatile unsigned*d=(volatile unsigned*)(dst+p+x*32);
     for(int j=0;j<32;j+=4){
      unsigned a=colors[s[j]],b=colors[s[j+1]],c=colors[s[j+2]],e=colors[s[j+3]];
      used|=a|b|c|e;
      d[j/4]=(a&255)|((b&255)<<8)|(c<<16)|(e<<24);
     }
     if(z!=7)s+=pitch;
    }
    used>>=16;
   }
   tags[y][x]=used;
   if(used)cycling[y]|=1u<<x;else cycling[y]&=~(1u<<x);
  }
 }
 repaint=0;
 if(mode!=1)plan();
}
static inline void convert_tiles(int mode,const unsigned char*src,const unsigned char*pal,volatile unsigned char*dst,const unsigned char*map){
 if(plan_tiles(mode,pal,map))draw_tiles(mode,src,dst);
}
static inline void present_tiles(const unsigned char*s,const unsigned char*p,volatile unsigned char*d,const unsigned char*m){
 convert_tiles(0,s,p,d,m);
}
