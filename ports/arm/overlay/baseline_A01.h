/* Indexed renderer to ARM display. One bit per 32x8 region.
 * A high LUT bit marks palette cycling. It drops out of shifted lanes. */
extern int hp_w,hp_h;
static unsigned pending[60], cycling[60], colors[256];
static int repaint=1;
void hp_dirty(int x,int y,int w,int h){
    if(w<=0||h<=0||x>=hp_w||y>=hp_h||x<=-w||y<=-h)return;
    int r=w>hp_w-x?hp_w:x+w,b=h>hp_h-y?hp_h:y+h;
    if(x<0)x=0;
    if(y<0)y=0;
    unsigned bits=(1u<<((r+31)>>5))-(1u<<(x>>5));
    for(int i=y>>3;i<((b+7)>>3);++i)pending[i]|=bits;
}
/* mode 0 host remap, 1 GAPI RGB565, 2 DIB RGB332, 3 DIB RGB565 */
static unsigned left_tile,top_tile,right_tile,bottom_tile;
static void convert_tiles(int mode,const unsigned char*src,const unsigned char*pal,
        volatile unsigned char*dst,const unsigned char*conversion){
    int changed=0;left_tile=hp_w/32;top_tile=hp_h/8;right_tile=bottom_tile=0;
    for(unsigned i=0;i<256;i++){
        const unsigned char*p=pal+3*i;
        unsigned c=(p[0]&224)|((p[1]>>3)&28)|(p[2]>>6);
        if(mode==1||mode==3)c=((p[0]&248)<<8)|((p[1]&252)<<3)|(p[2]>>3);
        else if(conversion)c=conversion[c];
        if(i>=217&&i<=244)c|=0x80000000u;
        if(c!=colors[i]){
            if(c>>31)changed=1;else repaint=1;
            colors[i]=c;
        }
    }
    for(unsigned row=0;row<hp_h/8;row++){
        unsigned mask=repaint?((1u<<(hp_w/32))-1):pending[row]|(changed?cycling[row]:0);
        pending[row]=0;
        for(unsigned col=0;mask;col++,mask>>=1){
            if(!(mask&1))continue;
            unsigned used=0,offset=row*8*hp_w+col*32;
            if(col<left_tile)left_tile=col;
            if(row<top_tile)top_tile=row;
            if(col>=right_tile)right_tile=col+1;
            bottom_tile=row+1;
            if(mode==1||mode==3){
                for(unsigned y=0;y<8;y++,offset+=hp_w){
                    const unsigned char*s=src+offset;
                    unsigned pos=mode==1?offset:(hp_h-1-row*8-y)*hp_w+col*32;
                    volatile unsigned*d=(volatile unsigned*)(dst+2*pos);
                    for(int j=0;j<16;j++,s+=2){
                        unsigned a=colors[s[0]],b=colors[s[1]];
                        used|=a|b;
                        d[j]=(a&65535)|(b<<16);
                    }
                }
            }else if(mode==2){
                for(unsigned y=0;y<8;y++,offset+=hp_w){
                    const unsigned char*s=src+offset;
                    volatile unsigned*d=(volatile unsigned*)(dst+(hp_h-1-row*8-y)*hp_w+col*32);
                    for(unsigned j=0;j<8;j++,s+=4){
                        unsigned a=colors[s[0]],b=colors[s[1]],c=colors[s[2]],e=colors[s[3]];
                        used|=a|b|c|e;
                        d[j]=(a&255)|(b<<8)|(c<<16)|(e<<24);
                    }
                }
            } else {
            for(unsigned y=0;y<8;y++,offset+=hp_w){
                const unsigned char*s=src+offset;
                volatile unsigned*d=(volatile unsigned*)(dst+offset);
                for(unsigned j=0;j<8;j++,s+=4){
                    unsigned a=colors[s[0]],b=colors[s[1]],c=colors[s[2]],e=colors[s[3]];
                    used|=a|b|c|e;
                    d[j]=(a&255)|(b<<8)|(c<<16)|(e<<24);
                }
            }
            }
            if(used>>31)cycling[row]|=1u<<col;else cycling[row]&=~(1u<<col);
        }
    }
    repaint=0;
}

static inline void present_tiles(const unsigned char*s,const unsigned char*p,volatile unsigned char*d,const unsigned char*m){
    convert_tiles(0,s,p,d,m);
}
