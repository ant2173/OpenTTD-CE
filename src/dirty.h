/* Indexed 640x240 to calibrated 8-bit display. One bit per 32x8 region.
 * A high LUT bit marks palette cycling. It drops out of shifted lanes. */
static unsigned pending[30], cycling[30], colors[256];
static int repaint=1;
void hp_dirty(int x,int y,int w,int h){
    if(w<=0||h<=0||x>=640||y>=240||x<=-w||y<=-h)return;
    int r=w>640-x?640:x+w,b=h>240-y?240:y+h;
    if(x<0)x=0;
    if(y<0)y=0;
    unsigned bits=(1u<<((r+31)>>5))-(1u<<(x>>5));
    for(int i=y>>3;i<((b+7)>>3);++i)pending[i]|=bits;
}
/* mode 0 calibrated 8-bit, 1 RGB565, 2 bottom-up DIB */
static unsigned left_tile,top_tile,right_tile,bottom_tile;
static void convert_tiles(int mode,const unsigned char*src,const unsigned char*pal,
        volatile unsigned char*dst,const unsigned char*conversion){
    int changed=0;left_tile=20;top_tile=30;right_tile=bottom_tile=0;
    for(unsigned i=0;i<256;i++){
        const unsigned char*p=pal+3*i;
        unsigned c=(p[0]&224)|((p[1]>>3)&28)|(p[2]>>6);
        if(mode==1)c=((p[0]&248)<<8)|((p[1]&252)<<3)|(p[2]>>3);
        else if(conversion)c=conversion[c];
        if(i>=217&&i<=244)c|=0x80000000u;
        if(c!=colors[i]){
            if(c>>31)changed=1;else repaint=1;
            colors[i]=c;
        }
    }
    for(unsigned row=0;row<30;row++){
        unsigned mask=repaint?0xfffffu:pending[row]|(changed?cycling[row]:0);
        pending[row]=0;
        for(unsigned col=0;mask;col++,mask>>=1){
            if(!(mask&1))continue;
            unsigned used=0,offset=row*5120+col*32;
            if(mode==1){
#ifdef HPC_SH3
                extern unsigned hp_tile565(volatile unsigned char*,const unsigned char*,const unsigned*);
                used=hp_tile565(dst+2*offset,src+offset,colors);
#else
                for(unsigned y=0;y<8;y++,offset+=640)
                    for(unsigned i=0;i<32;i++){
                        unsigned a=colors[src[offset+i]];used|=a;
                        ((volatile unsigned short*)dst)[offset+i]=a;
                    }
#endif
            } else if(mode==2){
                if(col<left_tile)left_tile=col;
                if(row<top_tile)top_tile=row;
                if(col>=right_tile)right_tile=col+1;
                bottom_tile=row+1;
                for(unsigned y=0;y<8;y++,offset+=640){
                    const unsigned char*s=src+offset;
                    volatile unsigned*d=(volatile unsigned*)(dst+(239-row*8-y)*640+col*32);
                    for(unsigned j=0;j<8;j++,s+=4){
                        unsigned a=colors[s[0]],b=colors[s[1]],c=colors[s[2]],e=colors[s[3]];
                        used|=a|b|c|e;
                        d[j]=(a&255)|(b<<8)|(c<<16)|(e<<24);
                    }
                }
            } else {
#ifdef HPC_SH3
            extern unsigned hp_tile32x8(volatile unsigned char*,const unsigned char*,const unsigned*);
            used=hp_tile32x8(dst+offset,src+offset,colors);
#else
            for(unsigned y=0;y<8;y++,offset+=640){
                const unsigned char*s=src+offset;
                volatile unsigned*d=(volatile unsigned*)(dst+offset);
                for(unsigned j=0;j<8;j++,s+=4){
                    unsigned a=colors[s[0]],b=colors[s[1]],c=colors[s[2]],e=colors[s[3]];
                    used|=a|b|c|e;
                    d[j]=(a&255)|(b<<8)|(c<<16)|(e<<24);
                }
            }
#endif
            }
            if(used>>31)cycling[row]|=1u<<col;else cycling[row]&=~(1u<<col);
        }
    }
    repaint=0;
}

static inline void present_tiles(const unsigned char*s,const unsigned char*p,volatile unsigned char*d,const unsigned char*m){
    convert_tiles(0,s,p,d,m);
}
