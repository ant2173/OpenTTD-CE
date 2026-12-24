/* ARMv4 Windows CE. Partial DIB output and opt-in GAPI. */
#include "dirty.h"
#include <stdint.h>
typedef unsigned char u8;typedef unsigned int u32;typedef void *H;typedef unsigned short W;typedef unsigned long D;typedef int B;
#define S(x) ((const W*)L##x)
extern H hp_instance;
extern H GetDC(H),CreateCompatibleDC(H),CreateDIBSection(H,const void*,unsigned,void**,H,D),SelectObject(H,H);
extern B DeleteObject(H),DeleteDC(H),BitBlt(H,int,int,int,int,H,int,int,D);
extern int ReleaseDC(H,H),GetDeviceCaps(H,int),ClientToScreen(H,void*);
extern int GetAsyncKeyState(int);
extern unsigned short RegisterClassW(const void*);
extern H CreateWindowExW(D,const W*,const W*,D,int,int,int,int,H,H,H,void*);
extern B ShowWindow(H,int),UpdateWindow(H),DestroyWindow(H),PeekMessageW(void*,H,unsigned,unsigned,unsigned),TranslateMessage(const void*);
extern long DispatchMessageW(const void*),DefWindowProcW(H,unsigned,D,long);
extern H GetForegroundWindow(void);
extern void trace(const char*);
extern void hp_pointer_event(unsigned,int,int);
extern void hp_key_event(unsigned,unsigned);
typedef struct {unsigned style;long(*proc)(H,unsigned,D,long);int cls,extra;H inst,icon,cursor,bg;const W*menu,*name;} WC;
typedef struct {H hwnd;unsigned msg;D wp;long lp;D time;long x,y;} MSG;
typedef struct {D size;long w,h;unsigned short planes,bpp;D compression,image;long xp,yp;D used,important;D color[256];} BMI;
static BMI bmi;static H win,screen,memdc,dib,oldbmp;static u8 *pixels;static int quit,direct,v_old;
extern unsigned long clock_ms(void);
extern void record(const char*,unsigned);
static int depth,rgb16;
static unsigned taps,arrows;
static unsigned keymask(unsigned k){
    return k==37?2:k==39?4:k==38?8:k==40?16:k=='A'?4096:k=='V'?8192:0;
}
static const char *notice;
static unsigned notice_until;static int overlay_dirty;
void hp_notice(const char *msg){overlay_dirty=1;notice=msg;notice_until=(unsigned)clock_ms()+1000;}
static long wndproc(H h,unsigned m,D w,long l){
    if(m==15||m==6||m==7)repaint=1;
    if(m==0x10||m==2){quit=1;return 0;}
    if(m>=0x200&&m<=0x205){hp_pointer_event(m-0x200,(int)(int16_t)(l&65535),(int)(int16_t)((l>>16)&65535));return 0;}
    if(m==8 || (m==6 && !(w&65535)))taps=0;
    if(m==0x100){
        if(w==76&&!(l&0x40000000L))taps|=16384;
        unsigned bit=keymask(w);
        if(bit && !(l & 0x40000000L)){taps|=bit;if(bit&30)arrows++;}
        hp_key_event((unsigned)w,0);return 0;}
    if(m==0x102){hp_key_event((unsigned)w,1);return 0;}
    return DefWindowProcW(h,m,w,l);
}
static int key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
static int origin(void){long xy[2]={0,0};return GetForegroundWindow()==win&&ClientToScreen(win,xy)&&xy[0]==0&&xy[1]==0;}
extern void checkpoint(const char*),log_memory(void),report(void);
extern int log_mark(void),GetSystemMetrics(int),FreeLibrary(H);
extern const char*log_file(void);
extern D GetLastError(void);
extern H LoadLibraryW(const W*),GetProcAddressW(H,const W*);
static unsigned fast_frames,gdi_frames,failures;
static int inactive;
#include "profile.h"
typedef struct {int w,h,x,y,bpp;unsigned flags;} Props;
static H previousBuffer,gx,(*begin)(void);
static int (*end)(void),(*closegx)(void);
static void stopgx(void){if(direct){direct=0;previousBuffer=0;closegx();repaint=1;trace("GAPI closed");}}
static H sym(const W*a,const W*b){H p=GetProcAddressW(gx,a);return p?p:GetProcAddressW(gx,b);}
#define GX(n,t) sym(S("?" #n "@@" t),S(#n))
static int trygx(void){
 if(!origin()||depth!=16){trace("GAPI requires foreground at origin and 16 bpp");return 0;}
 checkpoint("Probe GX.DLL");
 if(!gx)gx=LoadLibraryW(S("gx.dll"));
 if(!gx){record("GX.DLL load error",GetLastError());return 0;}
 int (*op)(H,D)=GX(GXOpenDisplay,"YAHPAUHWND__@@K@Z");
 if(!op)op=GX(GXOpenDisplay,"YAHPAXK@Z");
 closegx=GX(GXCloseDisplay,"YAHXZ");begin=GX(GXBeginDraw,"YAPAXXZ");end=GX(GXEndDraw,"YAHXZ");
 Props (*info)(void)=GX(GXGetDisplayProperties,"YA?AUGXDisplayProperties@@XZ");
 if(!op||!closegx||!begin||!end||!info){trace("GX exports missing");return 0;}
 if(!op(win,1)){record("GXOpenDisplay failed",GetLastError());return 0;}
 Props p=info();record("GX width",p.w);record("GX height",p.h);record("GX dx",p.x);record("GX dy",p.y);record("GX bpp",p.bpp);record("GX flags",p.flags);
 if(p.w!=hp_w||p.h!=hp_h||p.bpp!=16||p.x!=2||p.y!=hp_w*2||!(p.flags&128)){
  closegx();trace("Unsupported GX layout");return 0;}
 direct=1;repaint=1;checkpoint("GAPI RGB565 ready");return 1;
}
#include "status.h"
int hp_video_start(void){
 hp_w=GetSystemMetrics(0);hp_h=GetSystemMetrics(1);
 record("Screen width",hp_w);record("Screen height",hp_h);checkpoint("Create window");
 if(!((hp_w==640&&(hp_h==240||hp_h==480))||(hp_w==800&&hp_h==480)))return 0;
 WC wc={0,wndproc,0,0,hp_instance,0,0,0,0,S("OpenTTD_ARM_A02")};
 if(!RegisterClassW(&wc)){record("RegisterClass error",GetLastError());return 0;}
 win=CreateWindowExW(8,wc.name,S("OpenTTD ARM"),0x90000000u,0,0,hp_w,hp_h,0,0,hp_instance,0);
 if(!win){record("CreateWindow error",GetLastError());return 0;}
 ShowWindow(win,5);UpdateWindow(win);screen=GetDC(win);if(!screen)return 0;
 memdc=CreateCompatibleDC(screen);if(!memdc)return 0;
 depth=GetDeviceCaps(screen,12);record("Display bpp",depth);
 bmi.size=40;bmi.w=hp_w;bmi.h=hp_h;bmi.planes=1;
 if(depth==16){
  bmi.bpp=16;bmi.image=hp_w*hp_h*2;bmi.compression=3;
  bmi.color[0]=63488;bmi.color[1]=2016;bmi.color[2]=31;
  dib=CreateDIBSection(screen,&bmi,0,(void**)&pixels,0,0);
  if(dib&&pixels)rgb16=1;else {record("RGB565 DIB error",GetLastError());if(dib)DeleteObject(dib);}
 }
 if(!rgb16){
  bmi.compression=0;bmi.bpp=8;bmi.image=hp_w*hp_h;bmi.used=bmi.important=256;
  for(unsigned i=0;i<256;i++)bmi.color[i]=(((i>>5)*255/7)<<16)|((((i>>2)&7)*255/7)<<8)|((i&3)*255/3);
  dib=CreateDIBSection(screen,&bmi,0,(void**)&pixels,0,0);
 }
 if(!dib||!pixels||((D)pixels&3)){record("DIB error",GetLastError());return 0;}
 oldbmp=SelectObject(memdc,dib);if(!oldbmp||oldbmp==(H)-1)return 0;
 checkpoint(rgb16?"GDI RGB565 partial":"GDI RGB332 partial");return 1;
}
unsigned hp_video_poll(void){
    MSG m;while(PeekMessageW(&m,0,0,0,1)){if(m.msg==0x12)quit=1;TranslateMessage(&m);DispatchMessageW(&m);}
    extern int hp_edit_active(void);unsigned latched=taps;taps=0;
    if(quit)return 1;
 if(GetForegroundWindow()!=win){if(!inactive){pause_metrics();stopgx();checkpoint("Lost focus");inactive=1;}return 32768;}
 if(inactive){trace("Focus restored");inactive=0;repaint=1;}
 if((latched&16384)&&!hp_edit_active()){
  static char name[16];const char*n=log_file();int i=0;while(n[i]&&n[i]!='.'&&i<14){name[i]=n[i];i++;}name[i]=0;
  stats();reset_clock=1;hp_notice(log_mark()?name:"LOG WRITE FAILED");notice_until=clock_ms()+3000;
 }
 latched&=~16384u;
 int v=key('V');
 if(((latched&8192)||v)&&!v_old&&!hp_edit_active()){
  stats();reset_clock=1;
  unsigned switchStart=clock_ms();
  if(direct){stopgx();hp_notice("GDI");}else hp_notice(trygx()?"GAPI":"GDI ONLY");
  record("Video switch ms",clock_ms()-switchStart);report();
 }v_old=v;
    return (latched&~8192u)|(key(27)?2048:0)|(key(37)?2:0)|(key(39)?4:0)|(key(38)?8:0)|(key(40)?16:0)|(key(32)?32:0)|(key('M')?64:0)|(key('N')?128:0)|(key('X')?256:0)|(key('D')?512:0)|(key('F')?1024:0);
}
static int overlap(void){
 if(!notice)return 0;
 if(overlay_dirty)return 1;
 int x0=(hp_w/2-160)/32,x1=(hp_w/2+160+31)/32;
 unsigned mask=(1u<<x1)-(1u<<x0);
 for(int i=(hp_h/2-24)/8;i<(hp_h/2+24)/8;i++)if(rowmask[i]&mask)return 1;
 return 0;
}
void hp_video_frame(const u8*src,const u8*pal){
 unsigned t=clock_ms(),lock=0,driver=0,spent=0;
 if(GetForegroundWindow()!=win){pause_metrics();stopgx();repaint=1;return;}
 if(notice&&(int)(t-notice_until)>=0){notice=0;overlay_dirty=0;hp_dirty(hp_w/2-160,hp_h/2-24,320,48);}
 int mode=direct?1:rgb16?3:2;
 int changed=plan_tiles(mode,pal,0);
 int paintNotice=overlap();
 if(!changed&&!paintNotice){measured(t,clock_ms()-t,0,0,0);return;}
 if(direct){
  unsigned a=clock_ms();
  H d=origin()?begin():0;
  unsigned b=clock_ms();lock=b-a;
  if(d&&!((D)d&3)){
   if(previousBuffer&&previousBuffer!=d){
    repaint=1;changed=plan_tiles(1,pal,0);paintNotice=notice!=0;
   }
   previousBuffer=d;
   if(changed)draw_tiles(1,src,d);
   if(paintNotice){draw_banner(notice,0,d);overlay_dirty=0;}
   unsigned c=clock_ms();
   if(end()){
    fast_frames++;driver=clock_ms()-c;
    measured(t,(a-t)+(c-b),driver+lock,lock,1);return;
   }
  }else if(d)end();
  failures++;pause_metrics();stopgx();checkpoint("GAPI failed, using GDI");hp_notice("GDI FALLBACK");
  mode=rgb16?3:2;changed=plan_tiles(mode,pal,0);paintNotice=1;
 }
 if(changed)draw_tiles(mode,src,pixels);
 if(paintNotice){draw_banner(notice,0,0);overlay_dirty=0;}
 unsigned a=clock_ms();spent=a-t;
 int overlayCovered=0;
 for(unsigned i=0;i<count_regions;i++){
  Region r=regions[i];unsigned x=r.l*32,y=r.t*8,w=(r.r-r.l)*32,h=(r.b-r.t)*8;
  if(x<=hp_w/2-160&&x+w>=hp_w/2+160&&y<=hp_h/2-24&&y+h>=hp_h/2+24)overlayCovered=1;
  if(!BitBlt(screen,x,y,w,h,memdc,x,y,0xcc0020)){if(++failures<=3)record("BitBlt failed",GetLastError());repaint=1;}
 }
 if(!skip_sample){perf.area+=area;perf.calls+=count_regions;}
 if(paintNotice&&!overlayCovered){
  blit_banner();
  if(!skip_sample){perf.calls++;perf.area+=60;}
 }
 driver=clock_ms()-a;gdi_frames++;
 measured(t,spent,driver,0,1);
}
void hp_video_stop(void){
 extern void hp_audio_report(void);stats();hp_audio_report();log_memory();stopgx();if(gx)FreeLibrary(gx);
 if(oldbmp)SelectObject(memdc,oldbmp);if(dib)DeleteObject(dib);if(memdc)DeleteDC(memdc);if(screen)ReleaseDC(win,screen);if(win)DestroyWindow(win);
}
