#include "stdafx.h"
#include "openttd.h"
#include "functions.h"
#include "variables.h"
#include "window.h"
#include "hal.h"
#include "table/strings.h"
#include "thread.h"
#include "../engine/string.h"
extern const char* data_path(void);
extern void trace(const char*);
extern void fatal(const char*);
#ifdef HP_HOST_TEST
#include <sys/stat.h>
#endif
void platform_paths(void){
    char *p=strdup(data_path());
    _path.personal_dir=_path.game_data_dir=_path.data_dir=_path.lang_dir=_path.gm_dir=_path.scenario_dir=p;
    _path.autosave_dir=str_fmt("%ssavegame",p);
    _path.save_dir=str_fmt("%ssavegame/",p);
#ifdef HP_HOST_TEST
    mkdir(_path.autosave_dir,0700);
#endif
    _config_file=str_fmt("%sNO02.CFG",p);
}
void DeterminePaths(void){platform_paths();}
int GetLanguageList(char **files,int max){if(max<=0)return 0;files[0]=strdup("ENGLISH.LNG");return 1;}
bool FileExists(const char*p){FILE*f=fopen(p,"rb");if(!f)return false;fclose(f);return true;}
bool InsertTextBufferClipboard(Textbuf*tb){(void)tb;return false;}
void ShowInfo(const char*s){trace(s);}
void ShowOSErrorBox(const char*s){fatal(s);}
void ShowJoinStatusWindowAfterJoin(void){}
Thread* OTTDCreateThread(ThreadFunc f,void*p){(void)f;(void)p;return NULL;}
void* OTTDJoinThread(Thread*t){(void)t;return NULL;}
/* Application savegame folder; ASCII names, spaces and long filenames allowed. */
#ifdef HP_HOST_TEST
#include <dirent.h>
#include <sys/stat.h>
#else
typedef unsigned short Hpw;
typedef struct { uint32 attr,created[2],access[2],written[2],sizehi,sizelo,oid; Hpw name[260]; } HpFindData;
extern void* FindFirstFileW(const Hpw*,HpFindData*);
extern int FindNextFileW(void*,HpFindData*),FindClose(void*);
#endif
#define HP_FILES 128
static FiosItem slots[HP_FILES];
static char savepath[260];
static int same(const char*a,const char*b){
    while(*a&&tolower((unsigned char)*a)==tolower((unsigned char)*b)){a++;b++;}
    return tolower((unsigned char)*a)==tolower((unsigned char)*b);
}
static int savsuffix(const char*s){size_t n=strlen(s);return n>4&&same(s+n-4,".sav");}
static void append_file(const char*name,uint64 stamp,int*n){
    unsigned len=strlen(name);
    if(*n>=HP_FILES||len<5||len>sizeof(slots[0].title)-1||!savsuffix(name))return;
    if(len>=sizeof(slots[0].name))return;
    FiosItem *s=&slots[(*n)++];memset(s,0,sizeof *s);
    s->type=FIOS_TYPE_FILE;s->mtime=stamp;strcpy(s->name,name);memcpy(s->title,name,len-4);
}
FiosItem *FiosGetSavegameList(int *n,int mode){
    (void)mode;*n=0;
#ifdef HP_HOST_TEST
    DIR*d=opendir(_path.save_dir);
    if(d){struct dirent*e;while((e=readdir(d))!=NULL){
        char path[260];struct stat st;snprintf(path,sizeof path,"%s%s",_path.save_dir,e->d_name);
        if(!stat(path,&st)&&S_ISREG(st.st_mode))append_file(e->d_name,(uint64)st.st_mtime,n);
    }closedir(d);}
#else
    Hpw pattern[260];char path[260];HpFindData fd;
    snprintf(path,sizeof path,"%s*",_path.save_dir);
    extern int hp_wide(const char*,Hpw*);if(!hp_wide(path,pattern))return slots;
    void*h=FindFirstFileW(pattern,&fd);
    if(h&&(h!=(void*)-1)){
        do{
            if(fd.attr&16)continue;
            char name[260];unsigned j;
            for(j=0;j<259&&fd.name[j]&&fd.name[j]<128;j++)name[j]=(char)fd.name[j];
            if(fd.name[j])continue;
            name[j]=0;append_file(name,((uint64)fd.written[1]<<32)|fd.written[0],n);
        }while(FindNextFileW(h,&fd)&&*n<HP_FILES);
        FindClose(h);
    }
#endif
    {extern void record(const char*,unsigned);record("CF save files",*n);}
    return slots;
}
FiosItem *FiosGetScenarioList(int *n,int mode){(void)mode;*n=0;return NULL;}
void FiosFreeSavegameList(void){}
char *FiosBrowseTo(const FiosItem*i){if(i->type!=FIOS_TYPE_FILE)return NULL;snprintf(savepath,sizeof savepath,"%s%s",_path.save_dir,i->name);return savepath;}
StringID FiosGetDescText(const char **path,uint32 *tot){*path=_path.save_dir;*tot=0;return STR_EMPTY;}
bool FiosDelete(const char*name){(void)name;return false;}
void FiosMakeSavegameName(char*buf,const char*name,size_t size){
    if(!size)return;buf[0]=0;
    unsigned n=strlen(name);if(!n||n>59||name[0]=='.'||name[n-1]==' '||name[n-1]=='.')return;
    for(unsigned i=0;i<n;i++){
        unsigned c=(unsigned char)name[i];
        if(c<32||c>=127||strchr("\\/:*?\"<>|",c))return;
    }
    char final[64];snprintf(final,sizeof final,"%s%s",name,savsuffix(name)?"":".SAV");
    snprintf(buf,size,"%s%s",_path.save_dir,final);
}
int compare_FiosItems(const void*a,const void*b){
    const FiosItem*x=a,*y=b;
    int c=(_savegame_sort_order & SORT_BY_NAME)||x->mtime==y->mtime?strcmp(x->name,y->name):(x->mtime<y->mtime?-1:1);return (_savegame_sort_order&SORT_DESCENDING)?-c:c;
}
