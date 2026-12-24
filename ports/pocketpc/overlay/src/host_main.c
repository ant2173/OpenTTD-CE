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
extern void hp_pointer_event(unsigned,int,int);
static unsigned host_frames;
extern void hp_host_check(void);
extern void hp_host_import(const char*);
extern void hp_host_world(unsigned);
extern void ShowSaveLoadDialog(int);
extern void ShowGameOptions(void);

int pocket_sip_left;
void pocket_keyboard(void){pocket_sip_left=pocket_sip_left?0:85;}
void pocket_brightness(void){pocket_light_next();record("Brightness",pocket_light);}
void pocket_command(unsigned bit){record("Pocket action",bit);}
int hp_video_start(void){hp_w=320;hp_h=240;return 1;}
unsigned hp_video_poll(void){
    if(getenv("HP_TAPS")){
        unsigned at,x,y;
        const char*seq=getenv("HP_TAPS");int len=0;
        while(sscanf(seq,"%u,%u,%u;%n",&at,&x,&y,&len)==3 && len>0){
            if(at==host_frames){hp_pointer_event(1,x,y);hp_pointer_event(2,x,y);}
            seq+=len;
        }
    }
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
        hp_pointer_event(1,225,203);hp_pointer_event(2,225,203);
    }
    if(getenv("HP_GUI")&&host_frames==14){
        hp_pointer_event(1,225,203);hp_pointer_event(2,225,203);
    }
    if(getenv("HP_GUI")&&host_frames==23)ShowSaveLoadDialog(0);
    if(getenv("HP_GUI")&&host_frames==24){
        hp_pointer_event(1,110,98);hp_pointer_event(2,110,98);
    }
    if(getenv("HP_PAN")&&host_frames==12)ShowGameOptions();
    if(getenv("HP_PAN")&&host_frames==14){
        hp_pointer_event(1,300,150);hp_pointer_event(0,300,75);hp_pointer_event(2,300,75);
    }
    if(getenv("HP_GENERATE")&&host_frames==11){
        hp_pointer_event(1,152,58);hp_pointer_event(2,152,58);
        hp_pointer_event(1,30,121);hp_pointer_event(2,30,121);
        hp_pointer_event(1,30,136);hp_pointer_event(2,30,136);
    }
    if(getenv("HP_GENERATE")&&host_frames==13){
        hp_pointer_event(1,80,216);hp_pointer_event(2,80,216);
    }
    if((getenv("HP_NEW_GAME")||getenv("HP_GENERATE"))&&host_frames==10){
        hp_pointer_event(1,80,45);hp_pointer_event(2,80,45);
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
    if(getenv("HP_TAPS")||host_frames==1||host_frames==33||(getenv("HP_GENERATE")&&host_frames==11)){
        char buf[60];snprintf(buf,sizeof buf,"build/frame%u.ppm",host_frames);
        FILE*f=fopen(getenv("HP_TAPS")?buf:host_frames==1?"build/first.ppm":host_frames==11?"build/generator.ppm":"build/last.ppm","wb");
        if(!f)fatal("Cannot write host frame");
        fprintf(f,"P6\n%d %d\n255\n",hp_w,hp_h);
        for(unsigned i=0;i<hp_w*hp_h;i++){unsigned char q[3];light_color(pal+3*src[i],q);fwrite(q,1,3,f);}
        fclose(f);
    }
}
void hp_video_stop(void){}
void hp_status(const char*s,unsigned n){(void)s;(void)n;}
