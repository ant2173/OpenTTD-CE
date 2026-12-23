/* Run from a disposable, empty directory. Never overwrite a real bank. */
#include <assert.h>
#include <stdlib.h>
#include "../src/ce_audio.c"
static int count;
static unsigned tick;
unsigned long clock_ms(void){return tick;}
void hp_notice(const char*s){}
void trace(const char*s){}
void record(const char*s,unsigned v){}
int sndPlaySoundW(const void *p,unsigned f){
    if(p){
        const U8*b=p;
        assert(f==7&&!memcmp(b,"RIFF",4)&&rd(b+24)==11025&&rd(b+40)<=CAP);
        count++;
    }
    return 1;
}
int main(void){
    assert(!fopen("SAMPLE.CAT","rb"));
    assert(hp_audio_toggle()&&count==1);
    for(unsigned i=0;i<73;i++){tick+=5000;hp_effect(i,80);}
    assert(count>20&&!hp_audio_toggle());
    U8 file[73*8+73*64]={0};
    for(unsigned i=0;i<73;i++){
        U8*d=file+73*8+64*i;
        wr(file+i*8,d-file);wr(file+i*8+4,60);
        d[0]=3;wave_header(d+4,16);memset(d+48,137,16);
    }
    FILE*f=fopen("SAMPLE.CAT","wbx");assert(f);
    assert(fwrite(file,1,sizeof file,f)==sizeof file);fclose(f);
    assert(hp_audio_toggle()&&cat&&rd(wav[slot]+40)==16&&wav[slot][44]==137);
    hp_audio_stop();remove("SAMPLE.CAT");
    puts("Synth and fixture CAT PASS");
}
