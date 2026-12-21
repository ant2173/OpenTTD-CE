/* Host-only test: verify normal, injected read fault, and on-disk corruption. */
#include <stdio.h>
#include <stdlib.h>
#include "../generated/title_hashes.h"
extern unsigned hp_title_read(FILE*,unsigned char*,unsigned);
extern void hp_title_read_report(void);
void trace(const char*s){puts(s);}
void record(const char*s,unsigned v){printf("%s: %u\n",s,v);}
void fatal(const char*s){fprintf(stderr,"FAIL: %s\n",s);exit(1);}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    FILE*f=fopen(argv[1],"rb");if(!f)return 2;
    if(fseek(f,8,SEEK_SET))return 2;
    static unsigned char buf[HP_TITLE_BLOCK];
    unsigned total=8;
    while(total<HP_TITLE_SIZE){
        unsigned n=hp_title_read(f,buf,sizeof buf);
        if(!n)return 2;
        total+=n;
    }
    hp_title_read_report();
    if(total!=HP_TITLE_SIZE || fclose(f))return 2;
    puts("TITLE IO PASS");return 0;
}
