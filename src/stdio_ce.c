/* Minimal binary C stream bridge, single-threaded Windows CE 2.0. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef void *H;
typedef unsigned short W;
typedef unsigned long D;
extern H CreateFileW(const W*,D,D,H,D,D,H);
extern int ReadFile(H,void*,D,D*,H),WriteFile(H,const void*,D,D*,H),CloseHandle(H);
extern D SetFilePointer(H,long,long*,D);
struct CEFile {H h; long pos; unsigned flags; int eof,err;};
FILE *stdin, *stdout, *stderr;
enum { F_READ=1,F_WRITE=2,F_APPEND=4 };
extern int hp_wide(const char*,W*);
FILE *fopen(const char*name,const char*mode){
    W w[260]; unsigned fl=0; D access=0,creation=0;
    if(!name||!mode||!hp_wide(name,w))return 0;
    switch(*mode){case 'r':fl=F_READ;creation=3;break;case 'w':fl=F_WRITE;creation=2;break;case 'a':fl=F_WRITE|F_APPEND;creation=4;break;default:return 0;}
    for(const char*s=mode+1;*s;s++)if(*s=='+')fl|=F_READ|F_WRITE;else if(*s!='b'&&*s!='t')return 0;
    if(fl&F_READ)access|=0x80000000u;if(fl&F_WRITE)access|=0x40000000u;
    H h=CreateFileW(w,access,(fl&F_WRITE)?0:1,0,creation,0x80,0);
    if(!h||h==(H)-1)return 0;
    FILE*f=calloc(1,sizeof(*f));if(!f){CloseHandle(h);return 0;}
    f->h=h;f->flags=fl;
    if((fl&F_APPEND)&&fseek(f,0,SEEK_END)){fclose(f);return 0;}return f;
}
int fclose(FILE*f){if(!f)return EOF;int ok=CloseHandle(f->h);free(f);return ok?0:EOF;}
int fseek(FILE*f,long off,int dir){
    if(!f||dir<0||dir>2)return -1;
    D p=SetFilePointer(f->h,off,0,(D)dir);
    if(p>=0x80000000u){f->err=1;return -1;}f->pos=(long)p;f->eof=0;return 0;
}
long ftell(FILE*f){return f?f->pos:-1;}
void rewind(FILE*f){if(f){fseek(f,0,SEEK_SET);f->err=0;}}
int feof(FILE*f){return f?f->eof:0;}
int ferror(FILE*f){return f?f->err:1;}
int fflush(FILE*f){(void)f;return 0;} /* synchronous, no libc buffer */
/* The Stage02F CERF logs proved 8 KiB ReadFile corruption. Use the
 * successful sector-bounded bounce strategy for ALL binary reads. */
static unsigned char ce_read_bounce[512] __attribute__((aligned(32)));
size_t fread(void*p,size_t s,size_t n,FILE*f){
    if(!s||!n)return 0;
    if(!f||!(f->flags&F_READ)||n>0x7fffffffu/s){if(f)f->err=1;return 0;}
    D want=(D)(s*n), done=0;
    if(want>(D)(0x7fffffff-f->pos)){f->err=1;return 0;}
    while(done<want){
        D request=512-((D)f->pos&511),got=0;
        if(request>want-done)request=want-done;
        if(!ReadFile(f->h,ce_read_bounce,request,&got,0)||got>request){f->err=1;break;}
        const volatile unsigned char*src=ce_read_bounce;
        for(D j=0;j<got;j++)((unsigned char*)p)[done+j]=src[j];
        done+=got;f->pos+=(long)got;
        if(got<request){f->eof=1;break;}
    }
    return done/s;
}
size_t fwrite(const void*p,size_t s,size_t n,FILE*f){
    if(!s||!n)return 0;
    if(!f||!(f->flags&F_WRITE)||n>0x7fffffffu/s){if(f)f->err=1;return 0;}
    if((f->flags&F_APPEND)&&fseek(f,0,SEEK_END))return 0;
    D want=(D)(s*n),done=0;
    if(want>(D)(0x7fffffff-f->pos)){f->err=1;return 0;}
    while(done<want){
        D request=512-((D)f->pos&511),got=0;
        if(request>want-done)request=want-done;
        for(D j=0;j<request;j++)ce_read_bounce[j]=((const unsigned char*)p)[done+j];
        if(!WriteFile(f->h,ce_read_bounce,request,&got,0)||got>request){f->err=1;break;}
        done+=got;f->pos+=(long)got;
        if(got<request){f->err=1;break;}
    }
    return done/s;
}
int fgetc(FILE*f){unsigned char c;return fread(&c,1,1,f)==1?c:EOF;}
int getc(FILE*f){return fgetc(f);}
int fputc(int c,FILE*f){unsigned char b=(unsigned char)c;return fwrite(&b,1,1,f)==1?b:EOF;}
int putc(int c,FILE*f){return fputc(c,f);}
char *fgets(char*s,int n,FILE*f){if(!s||n<=0)return 0;int i=0;while(i<n-1){int c=fgetc(f);if(c==EOF)break;s[i++]=(char)c;if(c=='\n')break;}s[i]=0;return i||n==1?s:0;}
