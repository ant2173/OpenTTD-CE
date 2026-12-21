/* Small streaming RFC1950/1951 reader, no external library. Read only.
 * One 32 KiB dictionary, 512-byte input, canonical Huffman decoder.
 * Each call returns <= requested bytes; state persists over calls. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

typedef struct { uint16_t count[16], symbol[288]; } Huff;
static struct {
    FILE *f;
    uint8_t input[512], window[32768];
    unsigned inpos,inlen,bits,nbits,wp,total,stored,copy,dist,mode,last,done,err;
    unsigned s1,s2;
    Huff lit, dis;
} z;
static unsigned getbyte(void){
    if(z.inpos==z.inlen){z.inlen=(unsigned)fread(z.input,1,sizeof z.input,z.f);z.inpos=0;if(!z.inlen){z.err=1;return 0;}}
    return z.input[z.inpos++];
}
static unsigned bits(unsigned n){
    while(z.nbits<n){z.bits|=getbyte()<<z.nbits;z.nbits+=8;}
    unsigned v=z.bits&((1u<<n)-1);z.bits>>=n;z.nbits-=n;return v;
}
static void alignbyte(void){bits(z.nbits&7);}
static int build(Huff*h,const uint8_t*length,unsigned n){
    unsigned offs[16],i;int left=1;
    memset(h,0,sizeof *h);
    for(i=0;i<n;i++){if(length[i]>15)return 0;h->count[length[i]]++;}
    for(i=1;i<=15;i++){left=left*2-h->count[i];if(left<0)return 0;}
    offs[1]=0;for(i=1;i<15;i++)offs[i+1]=offs[i]+h->count[i];
    for(i=0;i<n;i++)if(length[i])h->symbol[offs[length[i]]++]=i;
    return 1;
}
static int sym(const Huff*h){
    unsigned code=0,first=0,index=0;
    for(unsigned len=1;len<=15;len++){
        code|=bits(1);unsigned count=h->count[len];
        if(code>=first&&code-first<count)return h->symbol[index+code-first];
        index+=count;first=(first+count)<<1;code<<=1;
    }
    z.err=1;return -1;
}
static int block(void){
    static const uint8_t order[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    z.last=bits(1);unsigned type=bits(2);
    if(type==0){
        alignbyte();unsigned n=bits(16),inv=bits(16);
        if((n^inv)!=65535)return 0;
        z.stored=n;z.mode=1;return !z.err;
    }
    uint8_t lengths[320];unsigned nl,nd;
    if(type==1){
        nl=288;nd=32;
        for(unsigned i=0;i<288;i++)lengths[i]=i<144?8:i<256?9:i<280?7:8;
        memset(lengths+288,5,32);
    }else if(type==2){
        Huff cl;uint8_t l[19]={0};
        nl=bits(5)+257;nd=bits(5)+1;unsigned nc=bits(4)+4;
        if(nl>286||nd>32)return 0;
        for(unsigned i=0;i<nc;i++)l[order[i]]=bits(3);
        if(!build(&cl,l,19))return 0;
        for(unsigned i=0;i<nl+nd;){
            int c=sym(&cl);if(c<0||z.err)return 0;
            if(c<16){lengths[i++]=(uint8_t)c;continue;}
            unsigned n,value=0;
            if(c==16){if(!i)return 0;value=lengths[i-1];n=bits(2)+3;}
            else if(c==17)n=bits(3)+3;
            else if(c==18)n=bits(7)+11;
            else return 0;
            if(n>nl+nd-i)return 0;
            while(n--)lengths[i++]=(uint8_t)value;
        }
    }else return 0;
    if(!lengths[256]||!build(&z.lit,lengths,nl)||!build(&z.dis,lengths+nl,nd))return 0;
    z.mode=2;return !z.err;
}
static int endblock(void){
    z.mode=0;if(!z.last)return 1;
    alignbyte();unsigned a=0;
    for(unsigned i=0;i<4;i++)a=(a<<8)|bits(8);
    if(z.err||a!=((z.s2<<16)|z.s1)){z.err=1;return 0;}
    z.done=1;return 1;
}
int hp_inflate_begin(FILE*f){
    memset(&z,0,sizeof z);z.f=f;z.s1=1;
    unsigned cmf=getbyte(),flg=getbyte();
    if(z.err||(cmf&15)!=8||(cmf>>4)>7||((cmf<<8)|flg)%31||(flg&32)){z.err=1;return 0;}
    return 1;
}
static void emit(unsigned v,uint8_t*out,unsigned*n){
    z.window[z.wp++&32767]=(uint8_t)v;out[(*n)++]=(uint8_t)v;z.total++;
    z.s1+=v;if(z.s1>=65521)z.s1-=65521;
    z.s2+=z.s1;if(z.s2>=65521)z.s2-=65521;
}
int hp_inflate_read(void*dst,unsigned cap){
    static const uint16_t lb[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    static const uint8_t le[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static const uint16_t db[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    uint8_t*out=dst;unsigned n=0;
    while(n<cap&&!z.done&&!z.err){
        if(z.total>=16u*1024*1024){z.err=1;break;}
        if(z.copy){emit(z.window[(z.wp-z.dist)&32767],out,&n);z.copy--;continue;}
        if(!z.mode){if(!block())z.err=1;continue;}
        if(z.mode==1){
            if(!z.stored){endblock();continue;}
            unsigned v=bits(8);if(!z.err)emit(v,out,&n);z.stored--;continue;
        }
        int c=sym(&z.lit);if(z.err||c<0)break;
        if(c<256){emit(c,out,&n);continue;}
        if(c==256){endblock();continue;}
        if(c>285){z.err=1;break;}
        c-=257;z.copy=lb[c]+bits(le[c]);int d=sym(&z.dis);
        if(d<0||d>=30){z.err=1;break;}
        unsigned extra=d<4?0:(unsigned)d/2-1;
        z.dist=db[d]+bits(extra);
        if(z.dist>z.total||z.dist>32768)z.err=1;
    }
    return z.err?-1:(int)n;
}
int hp_inflate_finish(void){
    uint8_t byte;
    if(z.done)return !z.err;
    /* SlLoadChunks consumed the terminator. No additional uncompressed data is valid. */
    return hp_inflate_read(&byte,1)==0 && z.done && !z.err;
}
