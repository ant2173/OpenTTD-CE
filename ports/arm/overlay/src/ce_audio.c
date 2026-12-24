/* Stage10. One asynchronous PCM voice. Never let Windows read a stack
   buffer or reuse a submitted buffer until stopped. No music driver. */
#include <stdio.h>
#include <string.h>
extern void *GetModuleHandleW(const unsigned short*),*GetProcAddressW(void*,const unsigned short*);
static int sndPlaySoundW(const void *p,unsigned flags){static int (*play)(const void*,unsigned);if(!play)play=GetProcAddressW(GetModuleHandleW(L"coredll.dll"),L"sndPlaySoundW");return play?play(p,flags):0;}
extern unsigned long clock_ms(void);
extern void trace(const char*);
extern void record(const char*,unsigned);
extern void hp_notice(const char*);
typedef unsigned char U8;
#define CAP 49152
static U8 wav[2][CAP+44] __attribute__((aligned(8)));
static unsigned offsets[74],until,slot,played,failed;
static FILE *cat;
static int active,enabled;
static unsigned rd(const U8*p){return p[0]|(p[1]<<8)|(p[2]<<16)|((unsigned)p[3]<<24);}
static void wr(U8*p,unsigned v){for(int i=0;i<4;i++,v>>=8)p[i]=v;}
static int bank(void){
    U8 t[73*8];
    if(fseek(cat,0,SEEK_END))return 0;
    long end=ftell(cat);
    if(end<(long)sizeof t || end>16777216 || fseek(cat,0,0) || fread(t,1,sizeof t,cat)!=sizeof t)return 0;
    unsigned first=rd(t);
    if(first<sizeof t || first%8 || first>(unsigned)end)return 0;
    offsets[73]=end;
    for(int i=72;i>=0;i--){
        offsets[i]=rd(t+8*i);
        if(offsets[i]<first || offsets[i]>offsets[i+1])return 0;
    }
    return 1;
}
static unsigned read_pcm(unsigned id,U8 *out){
    U8 h[512];
    unsigned span=offsets[id+1]-offsets[id],len=span<sizeof h?span:sizeof h;
    if(len<16||fseek(cat,offsets[id],0)||fread(h,1,len,cat)!=len)return 0;
    unsigned pos=h[0]+1,n=0;
    if(pos+12>len)return 0;
    if(h[0]>=13&&!memcmp(h+1,"Corrupt sound",13))n=span-pos;
    else {
        if(memcmp(h+pos,"RIFF",4)||memcmp(h+pos+8,"WAVE",4))return 0;
        pos+=12;
        int pcm=0;
        while(pos+8<=len){
            const U8 *tag=h+pos;
            unsigned size=rd(tag+4);pos+=8;
            if(size>span-pos)return 0;
            if(!memcmp(tag,"data",4)&&pcm){n=size;break;}
            if(size>len-pos)return 0;
            if(!memcmp(tag,"fmt ",4)){
                if(size<16||rd(h+pos)!=65537||h[pos+14]!=8||h[pos+15])return 0;
                pcm=1;
            }
            pos+=size+(size&1);
        }
    }
    if(!n)return 0;
    if(n>CAP)n=CAP;
    unsigned ready=pos<len?len-pos:0;
    if(ready>n)ready=n;
    if(ready)memcpy(out+44,h+pos,ready);
    if(n>ready&&fread(out+44+ready,1,n-ready,cat)!=n-ready)return 0;
    return n;
}
static void wave_header(U8*out,unsigned n){
    memcpy(out,"RIFF....WAVEfmt ",16);wr(out+16,16);wr(out+20,65537);
    wr(out+24,11025);wr(out+28,11025);wr(out+32,0x80001);
    memcpy(out+36,"data",4);wr(out+40,n);wr(out+4,36+n+(n&1));
    if(n&1)out[44+n]=128;

}

/* Short original cues for installations without the optional sound bank.
   Phase steps are Hz * 65536 / 11025. The engine's RNG stays untouched. */
static int triangle(unsigned x){
    int t=(x>>8)&255;
    return (t<128?t:255-t)-64;
}
static unsigned synth(unsigned id,U8 *data){
    unsigned n=960,f=440,g=660,noise=0,rise=0,pulse=0;
    switch(id){
    case 3:case 4:case 5:case 10:case 65:case 71:
        n=4608;f=522;g=659;noise=5;break;
    case 6:case 7:n=5120;f=183;g=275;break;
    case 14:case 20:n=3072;f=880;g=1320;pulse=1536;break;
    case 25:case 26:case 27:case 28:case 34:case 35:
        n=3072;f=220;g=330;rise=1;break;
    case 2:case 31:case 32:case 33:case 17:case 18:case 19:
        n=id==33?3200:1536;f=112;g=165;noise=55;pulse=id==33?640:0;break;
    case 8:case 9:case 13:case 24:n=4096;f=165;g=220;noise=32;rise=1;break;
    case 0:case 1:case 21:case 22:f=784;g=988;break;
    default:return 0;
    }
    unsigned a=0,b=0,seed=12345,u=0;
    f=f*65536/11025;g=g*65536/11025;
    for(unsigned i=0;i<n;i++,u++){
        if(pulse&&u==pulse)u=0;
        unsigned env=(pulse?pulse:n)-u;
        if(env>u)env=u;
        if(env>128)env=128;
        a+=f+(rise?i/3:0);b+=g+(rise?i/4:0);
        seed=seed*1664525u+1013904223u;
        int tone=(triangle(a)+triangle(b))/2;
        int hiss=(((int)(seed>>24)-128)*(int)noise)/128;
        data[i]=128+(tone+hiss)*(int)env/128;
    }
    return n;
}
static void stop_voice(void){if(active)sndPlaySoundW(0,0);active=0;}
void hp_audio_stop(void){
    stop_voice();enabled=0;
    if(cat){fclose(cat);cat=0;}
}
void hp_effect(unsigned id,unsigned volume){
    if(!enabled||id>=73||!volume)return;
    unsigned now=clock_ms();
    if(active&&(int)(now-until)<0)return;
    stop_voice();
    slot^=1;
    U8 *p=wav[slot];
    unsigned n=cat?read_pcm(id,p):0;
    if(!n){
        if(cat)failed++;
        n=synth(id,p+44);
        if(!n)return;
    }
    wave_header(p,n);
    if(volume<100)for(unsigned i=44;i<n+44;i++)p[i]=128+(((int)p[i]-128)*(int)volume)/100;
    active=sndPlaySoundW(p,7);
    if(active){played++;until=(unsigned)clock_ms()+(n*1000u)/11025u+30;}
    else {failed++;trace("sndPlaySoundW failed");hp_audio_stop();hp_notice("AUDIO ERROR");}
}
int hp_audio_toggle(void){
    extern void checkpoint(const char*);checkpoint(enabled?"Disabling audio":"Enabling audio");
    if(enabled){hp_audio_stop();hp_notice("SOUND OFF");return 0;}
    cat=fopen("SAMPLE.CAT","rb");
    if(cat&&!bank()){trace("Invalid SAMPLE.CAT");hp_audio_stop();}
    enabled=1;
    hp_notice(cat?"SOUND ON":"SYNTH SOUND");
    trace(cat?"CAT enabled":"Synth enabled");
    hp_effect(21,100);checkpoint(enabled?"Audio test submitted":"Audio test failed");
    return enabled;
}
void hp_audio_report(void){hp_audio_stop();}
void hp_audio_stats(void){record("Audio enabled",enabled);record("PCM played",played);record("PCM failures",failed);}
