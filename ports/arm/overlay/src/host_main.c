#include "dirty.h"
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <signal.h>
#include <execinfo.h>
#include <unistd.h>
static void crash(int sig){void*bt[50];int n=backtrace(bt,50);backtrace_symbols_fd(bt,n,2);_exit(128+sig);}
extern int run_sim(void);
const char*data_path(void){return "run/";}
unsigned long clock_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000ul+t.tv_nsec/1000000ul;}
void record(const char*s,unsigned v){printf("%s: %u\n",s,v);fflush(stdout);}
void trace(const char*s){puts(s);fflush(stdout);}
void fatal(const char*s){fprintf(stderr,"FAIL: %s\n",s);exit(1);}
void report(void){}
unsigned heap_report(void){return 0;}
void CSleep(int ms){(void)ms;}
void hp_progress(unsigned t){(void)t;}
void hp_phase(const char*p){(void)p;}
void hp_vehicle(unsigned a,unsigned b,unsigned c){(void)a;(void)b;(void)c;}
void hp_tile(unsigned a,unsigned b){(void)a;(void)b;}
int main(void){signal(SIGSEGV,crash);signal(SIGABRT,crash);return run_sim();}
static unsigned host_frames;
extern void hp_host_check(void);
extern void hp_host_import(const char*);
extern void hp_host_world(unsigned);
extern void ShowSaveLoadDialog(int);
extern void ShowGameOptions(void);

int hp_video_start(void){if(getenv("HP_W"))hp_w=atoi(getenv("HP_W"));if(getenv("HP_H"))hp_h=atoi(getenv("HP_H"));return (hp_w==640&&(hp_h==240||hp_h==480))||(hp_w==800&&hp_h==480);}
extern void hp_pointer_event(unsigned,int,int);
unsigned hp_video_poll(void){
    if(getenv("HP_ZOOM")&&host_frames==14){extern void hp_zoom_test(void);hp_zoom_test();}
    if(getenv("HP_IMPORT")&&host_frames==10)hp_host_import(getenv("HP_IMPORT"));
    if(getenv("HP_WORLD")&&host_frames==10)hp_host_world((unsigned)atoi(getenv("HP_WORLD")));
    if(getenv("HP_ROUNDTRIP")&&host_frames==20)hp_host_check();
    if(getenv("HP_COMPANY")&&host_frames==11){extern void hp_host_company(void);hp_host_company();}
    if(getenv("HP_GUI")&&host_frames==12)ShowSaveLoadDialog(2);
    if(getenv("HP_NAMED")&&host_frames==12)ShowSaveLoadDialog(2);
    if(getenv("HP_NAMED")&&host_frames==13){
        extern void hp_key_event(unsigned,unsigned);
        hp_key_event(21,1);
        const char*p="ALPHA Hills";while(*p)hp_key_event((unsigned char)*p++,1);
    }
    if(getenv("HP_NAMED")&&host_frames==14){
        hp_pointer_event(1,420,205);hp_pointer_event(2,420,205);
    }
    if(getenv("HP_GUI")&&host_frames==14){
        hp_pointer_event(1,420,205);hp_pointer_event(2,420,205);
    }
    if(getenv("HP_GUI")&&host_frames==23)ShowSaveLoadDialog(0);
    if(getenv("HP_GUI")&&host_frames==24){
        hp_pointer_event(1,240,98);hp_pointer_event(2,240,98);
    }
    if(getenv("HP_PAN")&&host_frames==12)ShowGameOptions();
    if(getenv("HP_PAN")&&host_frames==14){
        hp_pointer_event(1,300,150);hp_pointer_event(0,300,75);hp_pointer_event(2,300,75);
    }
    if(getenv("HP_GENERATE")&&host_frames==11){
        /* Dialog left=10, top=37; terrain row (12) = second col/row3;
         * water (13) second col/row4. Increase both. */
        hp_pointer_event(1,340,117);hp_pointer_event(2,340,117);
        hp_pointer_event(1,340,117);hp_pointer_event(2,340,117);
        hp_pointer_event(1,340,128);hp_pointer_event(2,340,128);
    }
    if(getenv("HP_GENERATE")&&host_frames==13){
        hp_pointer_event(1,260,190);hp_pointer_event(2,260,190);
    }
    if((getenv("HP_NEW_GAME")||getenv("HP_GENERATE"))&&host_frames==10){
        hp_pointer_event(1,200,50);hp_pointer_event(2,200,50);
    }
    if(getenv("HP_LONG")&&host_frames<850)return 0;
    if(getenv("HP_SCROLL")&&host_frames>=16&&host_frames<30)return host_frames<22?4:10;
    return host_frames>=33?1:0;
}
void hp_video_frame(const unsigned char*src,const unsigned char*pal){
    static unsigned out[800*480/4];
    unsigned char remap[256];
    for(int i=0;i<256;i++)remap[i]=255-i;
    present_tiles(src,pal,(unsigned char*)out,remap);
    for(int i=0;i<hp_w*hp_h;i++){
        const unsigned char*p=pal+3*src[i];
        if(((unsigned char*)out)[i]!=remap[(p[0]&224)|((p[1]>>3)&28)|(p[2]>>6)]){
            fprintf(stderr,"frame %u mismatch %d,%d\n",host_frames,i%hp_w,i/hp_w);
            fatal("Dirty output mismatch");
        }
    }
    host_frames++;
    if(host_frames==1||host_frames==33||(getenv("HP_GENERATE")&&host_frames==11)){
        FILE*f=fopen(host_frames==1?"build/first.ppm":host_frames==11?"build/generator.ppm":"build/last.ppm","wb");
        if(!f)fatal("Cannot write host frame");
        fprintf(f,"P6\n%d %d\n255\n",hp_w,hp_h);
        for(unsigned i=0;i<hp_w*hp_h;i++)fwrite(pal+3*src[i],1,3,f);
        fclose(f);
    }
}
void hp_video_stop(void){}
void hp_status(const char*s,unsigned n){(void)s;(void)n;}
