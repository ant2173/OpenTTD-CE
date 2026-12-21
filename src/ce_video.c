/* CE 2.0 calibrated direct display with GDI fallback. */
#include "dirty.h"
#include <stdint.h>
#include "hp2d.h"
typedef unsigned char u8;typedef unsigned int u32;typedef void *H;typedef unsigned short W;typedef unsigned long D;typedef int B;
#define S(x) ((const W*)L##x)
extern H hp_instance;
extern H GetDC(H),CreateCompatibleDC(H),CreateDIBSection(H,const void*,unsigned,void**,H,D),SelectObject(H,H);
extern B DeleteObject(H),DeleteDC(H),BitBlt(H,int,int,int,int,H,int,int,D);
extern int ReleaseDC(H,H),GetDeviceCaps(H,int),ClientToScreen(H,void*);
extern short GetAsyncKeyState(int);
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
static BMI bmi;static H win,screen,memdc,dib,oldbmp;static u8 *pixels;static int quit,direct,v_old;static u8 map[256];
extern unsigned long clock_ms(void);
extern void record(const char*,unsigned);
static int manual_gdi,stalled;
static unsigned failed_at,retry_at,focus_loss,origin_loss,layout_loss,busy_loss,
                retries,recoveries,fast_frames,gdi_frames;
static int calibrate(void);
static void try_direct(void){
    repaint=1;
    stalled=0;
    direct=calibrate();
    if(!direct)retry_at=(unsigned)clock_ms()+1200;
}
static long wndproc(H h,unsigned m,D w,long l){
    if(m==15||m==6||m==7)repaint=1;
    if(m==0x10||m==2){quit=1;return 0;}
    if(m>=0x200&&m<=0x205){hp_pointer_event(m-0x200,(int)(int16_t)(l&65535),(int)(int16_t)((l>>16)&65535));return 0;}
    if(m==0x100){hp_key_event((unsigned)w,0);return 0;}
    if(m==0x102){hp_key_event((unsigned)w,1);return 0;}
    return DefWindowProcW(h,m,w,l);
}
static int key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
static int origin(void){long xy[2]={0,0};return GetForegroundWindow()==win&&ClientToScreen(win,xy)&&xy[0]==0&&xy[1]==0;}
static int idle(void){for(unsigned n=0;n<200000;n++)if(!(LCDREG(GRCFGR)&16))return 1;return 0;}
static int calibrate(void){
    if(!origin()||GetDeviceCaps(screen,12)!=8)return 0;
    int old=SetKMode(1),ok=hp_layout()&&idle();SetKMode(old);if(!ok)return 0;
    for(unsigned pass=0;pass<2;pass++){
      if(!origin())return 0;
      for(unsigned i=0;i<256;i++)pixels[(239-i/16)*640+i%16]=(u8)(pass?255-i:i);
      if(!BitBlt(screen,0,0,16,16,memdc,0,0,0xcc0020)||!origin())return 0;
      old=SetKMode(1);if(!hp_layout()||!idle()){SetKMode(old);return 0;}
      unsigned bad=0;for(unsigned i=0;i<256;i++){u8 v=VRAM[(i/16)*640+i%16];if(!pass)map[i]=v;else if(v!=map[255-i])bad++;}
      SetKMode(old);if(bad)return 0;
    }
    unsigned diff=0;for(unsigned i=1;i<256;i++)diff|=map[i]^map[0];return diff!=0;
}
int hp_video_start(void){
    WC wc={0,wndproc,0,0,hp_instance,0,0,0,0,S("HpcOpenTTD09")};
    if(!RegisterClassW(&wc))return 0;
    win=CreateWindowExW(8,wc.name,S("hpc_openttd"),0x90000000u,0,0,640,240,0,0,hp_instance,0);
    if(!win)return 0;
    ShowWindow(win,5);UpdateWindow(win);screen=GetDC(win);if(!screen)return 0;
    memdc=CreateCompatibleDC(screen);if(!memdc)return 0;
    bmi.size=40;bmi.w=640;bmi.h=240;bmi.planes=1;bmi.bpp=8;bmi.image=153600;bmi.used=256;bmi.important=256;
    for(unsigned i=0;i<256;i++)bmi.color[i]=(((i>>5)*255/7)<<16)|((((i>>2)&7)*255/7)<<8)|((i&3)*255/3);
    dib=CreateDIBSection(screen,&bmi,0,(void**)&pixels,0,0);if(!dib||!pixels)return 0;
    oldbmp=SelectObject(memdc,dib);if(!oldbmp||oldbmp==(H)-1)return 0;
    trace("GDI RGB332 ready");
    try_direct();trace(direct?"Direct VRAM auto enabled":"VRAM unavailable; GDI mode");return 1;
}
unsigned hp_video_poll(void){
    MSG m;while(PeekMessageW(&m,0,0,0,1)){if(m.msg==0x12)quit=1;TranslateMessage(&m);DispatchMessageW(&m);}
    extern int hp_edit_active(void);int v=key('V')&&!hp_edit_active();if(v&&!v_old){repaint=1;
        if(direct&&!stalled){manual_gdi=1;direct=0;trace("Manual GDI");}
        else {manual_gdi=0;try_direct();trace(direct?"Direct VRAM mode":"VRAM unavailable; GDI mode");}
    }v_old=v;
    if(quit)return 1;
    return (key(27)?2048:0)|(key(37)?2:0)|(key(39)?4:0)|(key(38)?8:0)|(key(40)?16:0)|(key(32)?32:0)|(key('M')?64:0)|(key('N')?128:0)|(key('X')?256:0)|(key('D')?512:0)|(key('F')?1024:0);
}
static void rows(const u8*src,const u8*pal,volatile u8*dst,int raw){
    u32 lut[256];for(unsigned i=0;i<256;i++){const u8*p=pal+3*i;unsigned c=(p[0]&224)|((p[1]>>3)&28)|(p[2]>>6);lut[i]=raw?map[c]:c;}
    for(unsigned y=0;y<240;y++){
        volatile u32*d=(volatile u32*)(dst+(raw?y:239-y)*640);const u8*s=src+y*640;
        for(unsigned x=0;x<640;x+=4)d[x/4]=lut[s[x]]|(lut[s[x+1]]<<8)|(lut[s[x+2]]<<16)|(lut[s[x+3]]<<24);
    }
}
void hp_video_frame(const u8*src,const u8*pal){
    if(!manual_gdi){
        /* Never draw into a foreign window or an unverified framebuffer. */
        if(GetForegroundWindow()!=win){
            if(direct)focus_loss++;
            direct=0;stalled=0;repaint=1;retry_at=(unsigned)clock_ms();
            return;
        }
        unsigned now=(unsigned)clock_ms();
        long xy[2]={0,0};
        int aligned=ClientToScreen(win,xy)&&!xy[0]&&!xy[1];
        if(!aligned)origin_loss++;
        if(!direct && aligned && (int)(now-retry_at)>=0){
            retries++;
            try_direct();
            if(direct)recoveries++;
        }
        if(direct){
            if(aligned){
                int old=SetKMode(1),ok=0;
                if(!hp_layout())layout_loss++;
                else if(!idle())busy_loss++;
                else {present_tiles(src,pal,VRAM,map);ok=1;}
                SetKMode(old);
                if(ok){
                    if(stalled)recoveries++;
                    stalled=0;fast_frames++;return;
                }
            }
            /* Retain pending regions and refresh the full image on recovery. */
            repaint=1;
            if(!stalled){stalled=1;failed_at=now;}
            if(now-failed_at<220)return;
            stalled=0;direct=0;retry_at=now+800;
        }
    }
    gdi_frames++;
    rows(src,pal,pixels,0);BitBlt(screen,0,0,640,240,memdc,0,0,0xcc0020);
}
void hp_video_stop(void){
    record("Direct frames",fast_frames);record("GDI frames",gdi_frames);
    record("Focus losses",focus_loss);record("Origin failures",origin_loss);
    record("Layout failures",layout_loss);record("Busy timeouts",busy_loss);
    record("Auto retries",retries);record("Recoveries",recoveries);
    if(oldbmp)SelectObject(memdc,oldbmp);if(dib)DeleteObject(dib);if(memdc)DeleteDC(memdc);if(screen)ReleaseDC(win,screen);if(win)DestroyWindow(win);}
