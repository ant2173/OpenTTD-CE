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
static int manual_gdi,stalled,depth,approved16;
static unsigned taps,arrows,cal_error,small_blits,skips;
static unsigned keymask(unsigned k){
    return k==37?2:k==39?4:k==38?8:k==40?16:k=='A'?4096:k=='V'?8192:0;
}
static int layout_ok(void){return depth==16?hp_layout16():hp_layout();}
static const char *notice;
static unsigned notice_until;
void hp_notice(const char *msg){notice=msg;notice_until=(unsigned)clock_ms()+1000;}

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
    if(m==8 || (m==6 && !(w&65535)))taps=0;
    if(m==0x100){
        unsigned bit=keymask(w);
        if(bit && !(l & 0x40000000L)){taps|=bit;if(bit&30)arrows++;}
        hp_key_event((unsigned)w,0);return 0;}
    if(m==0x102){hp_key_event((unsigned)w,1);return 0;}
    return DefWindowProcW(h,m,w,l);
}
static int key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
static int origin(void){long xy[2]={0,0};return GetForegroundWindow()==win&&ClientToScreen(win,xy)&&xy[0]==0&&xy[1]==0;}
static int idle(void){for(unsigned n=0;n<200000;n++)if(!(LCDREG(GRCFGR)&16))return 1;return 0;}
static int calibrate(void){
    depth=GetDeviceCaps(screen,12);
    cal_error=1;
    if(!origin()||(depth!=8&&!(depth==16&&approved16)))return 0;
    int old=SetKMode(1),ok=layout_ok()&&idle();SetKMode(old);
    cal_error=2;if(!ok)return 0;
    for(unsigned pass=0;pass<2;pass++){
        cal_error=3;if(!origin())return 0;
        for(unsigned i=0;i<256;i++){
            unsigned idx=pass?255-i:i;
            pixels[(239-i/16)*640+i%16]=depth==16?
                (const u8[]){0,224,28,3,255,252,227,31}[idx&7]:idx;
        }
        if(!BitBlt(screen,0,0,16,16,memdc,0,0,0xcc0020)||!origin())return 0;
        old=SetKMode(1);if(!layout_ok()||!idle()){SetKMode(old);return 0;}
        unsigned bad=0;
        for(unsigned i=0;i<256;i++){
            unsigned off=i/16*640+i%16;
            if(depth==16){
                static const W rgb[]={0,0xf800,0x07e0,31,65535,0xffe0,0xf81f,0x07ff};
                if(((volatile W*)VRAM)[off]!=rgb[(pass?255-i:i)&7])bad++;
            }else{
                u8 v=VRAM[off];if(!pass)map[i]=v;else if(v!=map[255-i])bad++;
            }
        }
        SetKMode(old);cal_error=4;if(bad)return 0;
    }
    if(depth==8){
        unsigned diff=0;for(unsigned i=1;i<256;i++)diff|=map[i]^map[0];
        if(!diff)return 0;
    }
    cal_error=0;return 1;
}
#include "status.h"
int hp_video_start(void){
    WC wc={0,wndproc,0,0,hp_instance,0,0,0,0,S("HpcOpenTTD10")};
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
    depth=GetDeviceCaps(screen,12);record("Display bpp",depth);
    if(depth==8)try_direct();else manual_gdi=1;
    trace(direct?"Direct VRAM auto enabled":"GDI mode");return 1;
}
unsigned hp_video_poll(void){
    MSG m;while(PeekMessageW(&m,0,0,0,1)){if(m.msg==0x12)quit=1;TranslateMessage(&m);DispatchMessageW(&m);}
    extern int hp_edit_active(void);unsigned latched=taps;taps=0;
    if(quit)return 1;
    if(GetForegroundWindow()!=win)return 0;
    int v=key('V');
    if(((latched&8192)||v)&&!v_old&&!hp_edit_active()){repaint=1;
        if(direct){manual_gdi=1;direct=0;trace("Manual GDI");hp_notice("GDI");}
        else {manual_gdi=0;approved16=depth==16;try_direct();
            if(!direct&&depth!=8)manual_gdi=1;
            hp_notice(direct?"DIRECT VRAM":"GDI ONLY");
            record("Video probe",cal_error);trace(direct?"Direct VRAM mode":"VRAM unavailable; GDI mode");}
    }v_old=v;
    if(quit)return 1;
    return (latched&~8192u)|(key(27)?2048:0)|(key(37)?2:0)|(key(39)?4:0)|(key(38)?8:0)|(key(40)?16:0)|(key(32)?32:0)|(key('M')?64:0)|(key('N')?128:0)|(key('X')?256:0)|(key('D')?512:0)|(key('F')?1024:0);
}
void hp_video_frame(const u8*src,const u8*pal){
    if(notice && (int)((unsigned)clock_ms()-notice_until)>=0){
        notice=0;hp_dirty(160,96,320,48);
    }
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
                if(!layout_ok())layout_loss++;
                else if(!idle())busy_loss++;
                else {convert_tiles(depth==16,src,pal,VRAM,map);ok=1;}
                SetKMode(old);
                if(ok){
                    if(stalled)recoveries++;
                    stalled=0;fast_frames++;if(notice)banner(notice,0);return;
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
    if(GetForegroundWindow()!=win){repaint=1;return;}
    convert_tiles(2,src,pal,pixels,0);
    if(right_tile){
        unsigned x=left_tile*32,y=top_tile*8,w=right_tile*32-x,h=bottom_tile*8-y;
        if(w<640||h<240)small_blits++;
        if(!BitBlt(screen,x,y,w,h,memdc,x,y,0xcc0020))repaint=1;
    }else skips++;
    if(notice)banner(notice,0);
}
void hp_video_stop(void){
    extern void hp_audio_report(void);hp_audio_report();
    record("Arrow events",arrows);record("Partial GDI",small_blits);record("Skipped GDI",skips);
    record("Last probe",cal_error);
    record("Direct frames",fast_frames);record("GDI frames",gdi_frames);
    record("Focus losses",focus_loss);record("Origin failures",origin_loss);
    record("Layout failures",layout_loss);record("Busy timeouts",busy_loss);
    record("Auto retries",retries);record("Recoveries",recoveries);
    if(oldbmp)SelectObject(memdc,oldbmp);if(dib)DeleteObject(dib);if(memdc)DeleteDC(memdc);if(screen)ReleaseDC(win,screen);if(win)DestroyWindow(win);}
