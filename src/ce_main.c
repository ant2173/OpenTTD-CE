#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
typedef void *H;
typedef unsigned short W;
typedef unsigned long D;
#define WS(s) ((const W*)L##s)
extern int MessageBoxW(H,const W*,const W*,unsigned);
extern void ExitThread(D) __attribute__((noreturn));
extern D GetTickCount(void);
extern void Sleep(D);
extern H CreateFileW(const W*,D,D,H,D,D,H);
extern int WriteFile(H,const void*,D,D*,H),CloseHandle(H);
extern int run_sim(void);
extern size_t heap_peak(void);
#include "paths.h"
extern D GetModuleFileNameW(H,W*,D);
extern int CreateDirectoryW(const W*,void*);
static char logtext[16384];
static W wide[320];
static unsigned pos;
static void append(const char*s){while(*s&&pos+1<sizeof(logtext))logtext[pos++]=*s++;logtext[pos]=0;}
static void show(const char*s){unsigned i=0;while(s[i]&&i<319){wide[i]=(unsigned char)s[i];i++;}wide[i]=0;MessageBoxW(0,wide,WS("hpc_openttd 10"),0);}
static void flush_log(void){
    W path[260];if(!hp_wide("HPC10.TXT",path))return;
    H h=CreateFileW(path,0x40000000,0,0,2,0x80,0);
    if(h!=(H)-1&&h){D n=0;WriteFile(h,logtext,pos,&n,0);CloseHandle(h);}
}
const char*data_path(void){return "./";}
unsigned long clock_ms(void){return GetTickCount();}
unsigned heap_report(void){return (unsigned)heap_peak();}
void CSleep(int ms){if(ms>0)Sleep((D)ms);}
void runtime_print(const char*s){append(s);}
void trace(const char*s){append(s);append("\r\n");}
void record(const char*s,unsigned v){char b[128];snprintf(b,sizeof b,"%s: %u\r\n",s,v);append(b);}
void fatal(const char*s){extern void hp_audio_stop(void);hp_audio_stop();append("FAIL: ");append(s);append("\r\n");flush_log();show(s);ExitThread(1);}
void ce_assert(const char*s,const char*f,int line){char b[300];snprintf(b,sizeof b,"Assert %s:%d: %s",f,line,s);fatal(b);}
void abort(void){fatal("abort");}
void exit(int status){record("Exit code",(unsigned)status);flush_log();ExitThread((D)status);}
void report(void){flush_log();}
H hp_instance;
void ce_entry(H instance){hp_instance=instance;
    if(!set_directory(GetModuleFileNameW(instance,appdir,260)) &&
       !set_directory(GetModuleFileNameW(0,appdir,260)))
        fatal("Cannot locate executable. Use a shorter installation path.");
    W dir[260]; if(hp_wide("savegame",dir))CreateDirectoryW(dir,0);
    int status=run_sim();ExitThread((D)status);}
