/* Diagnostic reader for the bundled, original uncompressed title save.
 * The hashes validate data, not game state. Never fabricate missing bytes.
 * Retry a bad large read with sector-boundary reads into a separate buffer. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../generated/title_hashes.h"
extern void trace(const char*);
extern void record(const char*,unsigned);
extern void fatal(const char*);
int hp_loading_title;
static unsigned blocks, retries, small_mode;
void hp_title_reset(void){blocks=retries=small_mode=0;}
static unsigned char bounce[512] __attribute__((aligned(32)));
static unsigned hash_bytes(const unsigned char *p, unsigned n){
    unsigned h=2166136261u;
    while(n--) h=(h^*p++)*16777619u;
    return h;
}
static unsigned read_small(FILE *fh, unsigned char *dst, unsigned off, unsigned n, unsigned limit){
    if(fseek(fh,(long)off,SEEK_SET)!=0) return 0;
    unsigned done=0;
    while(done<n){
        unsigned request=limit-((off+done)&(limit-1));
        if(request>n-done)request=n-done;
        unsigned got=(unsigned)fread(bounce,1,request,fh);
        /* volatile byte access isolates the I/O buffer from the engine buffer. */
        const volatile unsigned char *src=bounce;
        for(unsigned j=0;j<got;j++)dst[done+j]=src[j];
        done+=got;
        if(got!=request)break;
    }
    return done;
}
static void mismatch(unsigned off,unsigned got,unsigned expected,unsigned actual,const char*method){
    char b[144];
    snprintf(b,sizeof b,"READ %s mismatch: file=%u got=%u expected=%08x actual=%08x",method,off,got,expected,actual);
    trace(b);
}
unsigned hp_title_read(FILE *fh,unsigned char *dst,unsigned capacity){
    long pos=ftell(fh);
    if(pos==(long)HP_TITLE_SIZE)return 0;
    if(pos<8 || (unsigned long)pos>HP_TITLE_SIZE || capacity!=HP_TITLE_BLOCK ||
       (((unsigned)pos-8u)%HP_TITLE_BLOCK)){
        fatal("Unexpected title stream position");return 0;
    }
    unsigned off=(unsigned)pos;
    unsigned want=HP_TITLE_SIZE-off;
    if(want>capacity)want=capacity;
    unsigned index=(off-8u)/HP_TITLE_BLOCK;
    if(index>=sizeof(title_hashes)/sizeof(title_hashes[0])){
        fatal("Unexpected title block index");return 0;
    }
    unsigned expected=title_hashes[index];
    unsigned got=small_mode?read_small(fh,dst,off,want,512):(unsigned)fread(dst,1,want,fh);
#ifdef HP_INJECT_READ_FAULT
    if(index==0 && got>1137 && !small_mode)dst[1137]^=0xff;
#endif
    unsigned actual=hash_bytes(dst,got);
    if(got!=want || actual!=expected){
        mismatch(off,got,expected,actual,small_mode?"512":"8192");
        retries++;
        got=read_small(fh,dst,off,want,512);actual=hash_bytes(dst,got);
        small_mode=1;
        if(got!=want || actual!=expected){
            mismatch(off,got,expected,actual,"512 retry");
            got=read_small(fh,dst,off,want,128);actual=hash_bytes(dst,got);
            if(got!=want || actual!=expected){
                mismatch(off,got,expected,actual,"128 retry");
                fatal("TITLE.DAT read integrity failure");return 0;
            }
        }
        trace("READ recovery: reference hash matched");
    }
    blocks++;
    if(index==0)trace("READ first 8192-byte block matches reference");
    if(off+want==HP_TITLE_SIZE)trace("READ all title blocks match reference");
    return got;
}
void hp_title_read_report(void){
    if(blocks!=sizeof(title_hashes)/sizeof(title_hashes[0]))fatal("Not all title blocks verified");
    record("Verified title blocks",blocks);
    record("Title read recoveries",retries);
    record("Sector read mode",small_mode);
    trace("Title stream verification done");
}
