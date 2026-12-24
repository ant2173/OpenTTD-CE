#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#ifdef __arm__
extern void arm_forward(void*,const void*,unsigned);
extern void arm_backward(void*,const void*,unsigned);
extern void arm_fill(void*,unsigned,unsigned);
#endif
void *memset(void*d,int c,size_t n){
    unsigned char*p=d;unsigned v=(unsigned char)c;
    while(n&&((uintptr_t)p&3)){*p++=v;--n;}
    unsigned w=v*0x01010101u;
#ifdef __arm__
    if(n>=96){unsigned k=n&~31u;arm_fill(p,w,k);p+=k;n-=k;}
#endif
    while(n>=16){unsigned*a=(unsigned*)p;a[0]=a[1]=a[2]=a[3]=w;p+=16;n-=16;}
    while(n>=4){*(unsigned*)p=w;p+=4;n-=4;}
    while(n--)*p++=v;return d;
}
void *memcpy(void*d,const void*s,size_t n){
    unsigned char*p=d;const unsigned char*q=s;
    if(!(((uintptr_t)p^(uintptr_t)q)&3)){
        while(n&&((uintptr_t)p&3)){*p++=*q++;--n;}
#ifdef __arm__
        if(n>=96){unsigned k=n&~31u;arm_forward(p,q,k);p+=k;q+=k;n-=k;}
#endif
        while(n>=16){
            unsigned*a=(unsigned*)p;const unsigned*b=(const unsigned*)q;
            a[0]=b[0];a[1]=b[1];a[2]=b[2];a[3]=b[3];
            p+=16;q+=16;n-=16;
        }
        while(n>=4){*(unsigned*)p=*(const unsigned*)q;p+=4;q+=4;n-=4;}
    }
    while(n--)*p++=*q++;return d;
}
void *memmove(void*d,const void*s,size_t n){
    unsigned char*p=d;const unsigned char*q=s;
    if((uintptr_t)p<=(uintptr_t)q||(uintptr_t)p-(uintptr_t)q>=n)return memcpy(d,s,n);
    if(!(((uintptr_t)p^(uintptr_t)q)&3)){
        while(n&&((uintptr_t)(p+n)&3)){--n;p[n]=q[n];}
#ifdef __arm__
        if(n>=96){unsigned k=n&~31u;arm_backward(p+n,q+n,k);n-=k;}
#endif
        while(n>=16){
            n-=16;unsigned*a=(unsigned*)(p+n);const unsigned*b=(const unsigned*)(q+n);
            a[3]=b[3];a[2]=b[2];a[1]=b[1];a[0]=b[0];
        }
        while(n>=4){n-=4;*(unsigned*)(p+n)=*(const unsigned*)(q+n);}
    }
    while(n){--n;p[n]=q[n];}return d;
}
int memcmp(const void*a,const void*b,size_t n){
    const unsigned char*p=a,*q=b;while(n--){if(*p!=*q)return(int)*p-*q;++p;++q;}return 0;
}
