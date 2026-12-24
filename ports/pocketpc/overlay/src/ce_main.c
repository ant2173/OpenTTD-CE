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
#include "log.h"
const char*data_path(void){return "./";}
unsigned long clock_ms(void){return GetTickCount();}
unsigned heap_report(void){return (unsigned)heap_peak();}
void CSleep(int ms){if(ms>0)Sleep((D)ms);}
void runtime_print(const char*s){append(s);}
extern void pocket_release(void);
void fatal(const char*s){pocket_release();extern void hp_audio_stop(void);flush_log();hp_audio_stop();append("FAIL: ");append(s);append("\r\n");flush_log();show(s);ExitThread(1);}
void ce_assert(const char*s,const char*f,int line){char b[300];snprintf(b,sizeof b,"Assert %s:%d: %s",f,line,s);fatal(b);}
void abort(void){fatal("abort");}
void exit(int status){pocket_release();record("Exit code",(unsigned)status);flush_log();ExitThread((D)status);}
void report(void){flush_log();}
H hp_instance;
void ce_entry(H instance){hp_instance=GetModuleHandleW(0);instance=hp_instance;
    if(!set_directory(GetModuleFileNameW(instance,appdir,260)) &&
       !set_directory(GetModuleFileNameW(0,appdir,260)))
        fatal("Cannot locate executable. Use a shorter installation path.");
    startlog();
    W dir[260]; if(hp_wide("savegame",dir))CreateDirectoryW(dir,0);
    const char *files[]={"TRG1R.GRF","TRGIR.GRF","TRGCR.GRF","TRGHR.GRF","TRGTR.GRF","ENGLISH.LNG","TITLE.DAT","AUTORAIL.GRF","CANALSW.GRF","NSIGNAL.GRF","OPENTTD.GRF","TRKFOUND.GRF","DOSDUMMY.GRF","SAMPLE.CAT"};
    int missing=0;
    for(unsigned i=0;i<sizeof(files)/sizeof(files[0]);i++){
        FILE*f=fopen(files[i],"rb");unsigned n=0;
        if(f){if(!fseek(f,0,SEEK_END))n=ftell(f);fclose(f);}
        record(files[i],n);
        if(!n&&i<7&&!missing)missing=i+1;
    }
    checkpoint("Resource sizes checked");
    if(missing){char b[120];snprintf(b,sizeof b,"Missing or empty %s. See %s in logs.",files[missing-1],log_file());fatal(b);}
    int status=run_sim();checkpoint("NORMAL EXIT");ExitThread((D)status);}
