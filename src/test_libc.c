#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <limits.h>
extern int hp_snprintf(char*,size_t,const char*,...);
extern long hp_strtol(const char*,char**,int);
extern unsigned long hp_strtoul(const char*,char**,int);
extern void hp_qsort(void*,size_t,size_t,int(*)(const void*,const void*));
static int cmp(const void*a,const void*b){int x=*(const int*)a,y=*(const int*)b;return (x>y)-(x<y);}
void runtime_print(const char*s){fputs(s,stderr);}
int main(void){
    char a[128],b[128],*e1,*e2;
    const char*fmt="%s/%#08x/%-8d/%05d/%.2s/%llu/%ld";
    int n1=snprintf(a,sizeof a,fmt,"data",42,-17,-5,"English",1234567890123ull,12345l);
    int n2=hp_snprintf(b,sizeof b,fmt,"data",42,-17,-5,"English",1234567890123ull,12345l);
    assert(n1==n2&&!strcmp(a,b));
    assert(hp_snprintf(b,5,"%s","123456")==6&&!strcmp(b,"1234"));
    const char*s[]={"0","-21","  +0x2a!","0377","1z","no","-9999999999999999999999999999","9999999999999999999999999999"};
    for(unsigned i=0;i<sizeof(s)/sizeof(*s);i++){
        assert(strtol(s[i],&e1,0)==hp_strtol(s[i],&e2,0)&&e1==e2);
        assert(strtoul(s[i],&e1,0)==hp_strtoul(s[i],&e2,0)&&e1==e2);
    }
    int arr[]={4,2,3,-2,4,0,9,-12};
    hp_qsort(arr,8,sizeof(int),cmp);for(int i=1;i<8;i++)assert(arr[i-1]<=arr[i]);
    puts("LIBC HOST PASS");return 0;
}
