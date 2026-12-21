#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
size_t strlen(const char*s){const char*p=s;while(*p)p++;return (size_t)(p-s);}
char*strcpy(char*d,const char*s){char*p=d;while((*p++=*s++));return d;}
char*strncpy(char*d,const char*s,size_t n){char*p=d;while(n&&*s){*p++=*s++;n--;}while(n--)*p++=0;return d;}
char*strcat(char*d,const char*s){strcpy(d+strlen(d),s);return d;}
int strcmp(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return (unsigned char)*a-(unsigned char)*b;}
int strncmp(const char*a,const char*b,size_t n){while(n&&*a&&*a==*b){a++;b++;n--;}return n?(unsigned char)*a-(unsigned char)*b:0;}
char*strchr(const char*s,int c){do{if((unsigned char)*s==(unsigned char)c)return (char*)s;}while(*s++);return 0;}
char*strdup(const char*s){size_t n=strlen(s)+1;char*p=malloc(n);if(p)memcpy(p,s,n);return p;}
int tolower(int c){return c>='A'&&c<='Z'?c+32:c;}
int toupper(int c){return c>='a'&&c<='z'?c-32:c;}
int isdigit(int c){return c>='0'&&c<='9';}
int isspace(int c){return c==' '||(c>=9&&c<=13);}
int isalpha(int c){return (tolower(c)>='a'&&tolower(c)<='z');}
int isalnum(int c){return isalpha(c)||isdigit(c);}
int abs(int x){return x<0?-x:x;}
char*getenv(const char*s){(void)s;return 0;}
static unsigned digit(int c){return isdigit(c)?c-'0':isalpha(c)?tolower(c)-'a'+10:99;}
static unsigned long parse(const char*s,char**end,int base,int*negative,int*overflow){
    const char*start=s;unsigned long v=0;
    while(isspace(*s))s++;
    *negative=0;*overflow=0;
    if(*s=='+'||*s=='-'){*negative=*s=='-';s++;}
    if((base==0||base==16)&&s[0]=='0'&&(s[1]=='x'||s[1]=='X')&&digit(s[2])<16){s+=2;base=16;}
    if(!base)base=*s=='0'?8:10;
    if(base<2||base>36){if(end)*end=(char*)start;return 0;}
    const char*digits=s;
    while(digit(*s)<(unsigned)base){
        unsigned d=digit(*s++);
        if(v>(ULONG_MAX-d)/(unsigned)base)*overflow=1;
        if(!*overflow)v=v*base+d;
    }
    if(end)*end=(char*)(s==digits?start:s);
    return *overflow?ULONG_MAX:v;
}
unsigned long strtoul(const char*s,char**e,int base){int neg,ov;unsigned long v=parse(s,e,base,&neg,&ov);return ov?ULONG_MAX:neg?0ul-v:v;}
long strtol(const char*s,char**e,int base){int neg,ov;unsigned long v=parse(s,e,base,&neg,&ov);if(ov||v>(unsigned long)LONG_MAX+(unsigned)neg)return neg?LONG_MIN:LONG_MAX;return neg?(long)(0ul-v):(long)v;}
int atoi(const char*s){return (int)strtol(s,0,10);}
static void swap(unsigned char*a,unsigned char*b,size_t n){while(n--){unsigned char t=*a;*a++=*b;*b++=t;}}
static void sift(unsigned char*b,size_t root,size_t n,size_t width,int(*cmp)(const void*,const void*)){
    while(root<n/2){size_t ch=root*2+1;if(ch+1<n&&cmp(b+ch*width,b+(ch+1)*width)<0)ch++;if(cmp(b+root*width,b+ch*width)>=0)return;swap(b+root*width,b+ch*width,width);root=ch;}
}
void qsort(void*p,size_t n,size_t w,int(*cmp)(const void*,const void*)){unsigned char*b=p;if(!w||n<2)return;for(size_t i=n/2;i>0;i--)sift(b,i-1,n,w,cmp);while(n>1){--n;swap(b,b+n*w,w);sift(b,0,n,w,cmp);}}
typedef struct {char*d;size_t cap,n;} Out;
static void emit(Out*o,char c){if(o->cap&&o->n<o->cap-1)o->d[o->n]=c;o->n++;}
static void pad(Out*o,char c,int n){while(n-->0)emit(o,c);}
static int min_i(int a,int b){return a<b?a:b;}
int vsnprintf(char*d,size_t cap,const char*fmt,va_list args){
    Out o={d,cap,0};
    while(*fmt){
        if(*fmt!='%'){emit(&o,*fmt++);continue;}
        fmt++;if(*fmt=='%'){emit(&o,*fmt++);continue;}
        int left=0,plus=0,space=0,zero=0,alt=0,width=0,prec=-1,len=0;
        for(;;){if(*fmt=='-')left=1;else if(*fmt=='+')plus=1;else if(*fmt==' ')space=1;else if(*fmt=='0')zero=1;else if(*fmt=='#')alt=1;else break;fmt++;}
        if(*fmt=='*'){width=va_arg(args,int);fmt++;if(width<0){left=1;width=width==INT_MIN?INT_MAX:-width;}}
        else while(isdigit(*fmt)){if(width<100000)width=width*10+(*fmt-'0');fmt++;}
        if(*fmt=='.'){fmt++;prec=0;if(*fmt=='*'){prec=va_arg(args,int);fmt++;}else while(isdigit(*fmt)){if(prec<100000)prec=prec*10+(*fmt-'0');fmt++;}}
        if(*fmt=='l'){len=1;fmt++;if(*fmt=='l'){len=2;fmt++;}}else if(*fmt=='h'){fmt++;if(*fmt=='h')fmt++;}else if(*fmt=='z'){len=1;fmt++;}
        char c=*fmt;if(!c)break;fmt++;
        if(c=='s'||c=='c'){
            char ch[2]={0};const char*s;
            if(c=='c'){ch[0]=(char)va_arg(args,int);s=ch;}else{s=va_arg(args,const char*);if(!s)s="(null)";}
            int n=c=='c'?1:(int)strlen(s);if(prec>=0&&c=='s')n=min_i(n,prec);
            if(!left)pad(&o,' ',width-n);for(int i=0;i<n;i++)emit(&o,s[i]);if(left)pad(&o,' ',width-n);continue;
        }
        unsigned base=c=='x'||c=='X'||c=='p'?16:c=='o'?8:10;
        unsigned long long v=0;char sign=0;int neg=0;
        if(c=='d'||c=='i'){long long x=len==2?va_arg(args,long long):len==1?va_arg(args,long):va_arg(args,int);neg=x<0;v=neg?0ull-(unsigned long long)x:(unsigned long long)x;sign=neg?'-':plus?'+':space?' ':0;}
        else if(c=='p'){v=(uintptr_t)va_arg(args,void*);alt=1;}
        else if(c=='u'||c=='x'||c=='X'||c=='o'){v=len==2?va_arg(args,unsigned long long):len==1?va_arg(args,unsigned long):va_arg(args,unsigned);}
        else {emit(&o,'?');break;}
        char buf[64];int n=0;unsigned long long original=v;
        if(v||prec!=0)do{unsigned r=v%base;buf[n++]=(r<10?'0'+r:(c=='X'?'A':'a')+r-10);v/=base;}while(v);
        int prefix=alt&&base==16&&(original||c=='p')?2:alt&&base==8&&(!n||buf[n-1]!='0')?1:0;
        int zeros=prec>n?prec-n:0;int blanks=width-!!sign-prefix-zeros-n;
        if(zero&&!left&&prec<0&&blanks>0){zeros+=blanks;blanks=0;}
        if(!left)pad(&o,' ',blanks);if(sign)emit(&o,sign);
        if(prefix){emit(&o,'0');if(prefix==2)emit(&o,c=='X'?'X':'x');}
        pad(&o,'0',zeros);while(n)emit(&o,buf[--n]);if(left)pad(&o,' ',blanks);
    }
    if(cap)d[o.n<cap?o.n:cap-1]=0;return (int)o.n;
}
int snprintf(char*d,size_t n,const char*f,...){va_list a;va_start(a,f);int r=vsnprintf(d,n,f,a);va_end(a);return r;}
int vsprintf(char*d,const char*f,va_list a){return vsnprintf(d,(size_t)-1,f,a);}
int sprintf(char*d,const char*f,...){va_list a;va_start(a,f);int r=vsprintf(d,f,a);va_end(a);return r;}
extern void runtime_print(const char*);
int vfprintf(FILE*f,const char*s,va_list a){char b[1024];int n=vsnprintf(b,sizeof b,s,a);if(!f){runtime_print(b);return n;}size_t z=strlen(b);return fwrite(b,1,z,f)==z?n:-1;}
int fprintf(FILE*f,const char*s,...){va_list a;va_start(a,s);int r=vfprintf(f,s,a);va_end(a);return r;}
int printf(const char*s,...){va_list a;va_start(a,s);int r=vfprintf(0,s,a);va_end(a);return r;}
int fputs(const char*s,FILE*f){if(!f){runtime_print(s);return 0;}size_t n=strlen(s);return fwrite(s,1,n,f)==n?0:EOF;}
int sscanf(const char*s,const char*f,...){if(strcmp(f,"%d"))return 0;char*e;long v=strtol(s,&e,10);if(e==s)return 0;va_list a;va_start(a,f);*va_arg(a,int*)=(int)v;va_end(a);return 1;}
