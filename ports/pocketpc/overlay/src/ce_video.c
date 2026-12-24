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
void pocket_command(unsigned bit){taps|=bit;}
static int pocket_key(int k){
    switch(k){
    case 37:return 38;case 38:return 39;case 39:return 40;case 40:return 37;
    default:return k;
    }
}
static unsigned special(unsigned v){
    switch(v){
    case 0x70:case 0xc1:return 1u<<16;
    case 0x71:case 0xc2:return 1u<<17;
    case 0x72:case 0xc3:return 256;
    case 0x73:case 0xc4:return 1u<<18;
    case 13:return 32;
    default:return 0;
    }
}
static unsigned held;
static unsigned lastApp[4],pendingControl;
static void app_event(unsigned vk){
    unsigned index=vk>=0xc1?vk-0xc1:vk-0x70;
    if(index>=4)return;
    unsigned now=clock_ms();
    if(lastApp[index] && now-lastApp[index]<130)return;
    lastApp[index]=now;
    taps|=special(vk);
    record("Pocket VK",vk);
}

extern int hp_edit_active(void);
static void pocket_focus(int on);

static unsigned keymask(unsigned k){
    return k==37?2:k==39?4:k==38?8:k==40?16:k=='A'?4096:k=='V'?8192:0;
}
static const char *notice;
static unsigned notice_until;static int overlay_dirty;
void hp_notice(const char *msg){overlay_dirty=1;notice=msg;notice_until=(unsigned)clock_ms()+1000;}
void pocket_brightness(void){
    pocket_light_next();record("Brightness",pocket_light);
    hp_notice(pocket_light==0?"ORIGINAL":pocket_light==1?"BRIGHT":"EXTRA BRIGHT");
    notice_until=clock_ms()+450;
}
static long wndproc(H h,unsigned m,D w,long l){
    if(m==15||m==6||m==7)repaint=1;
    if(m==0x10||m==2){quit=1;return 0;}
    if(m>=0x200&&m<=0x205){hp_pointer_event(m-0x200,319-(int)(int16_t)(l>>16),(int)(int16_t)l);return 0;}
    if(m==8 || (m==6 && !(w&65535))){taps=held=0;pocket_focus(0);}
    if(m==0x312){
        unsigned vk=((D)l>>16)&65535;
        if(!vk)vk=w;
        if(special(vk)&&vk!=13&&GetForegroundWindow()==win)app_event(vk);
        return 0;
    }
    if(m==0x101||m==0x105){held&=~special(w);if(w==pendingControl)pendingControl=0;return 0;}
    if(m==0x104&&special(w)&&w!=13)m=0x100;
    if(m==0x100){
        unsigned action=special(w);
        pendingControl=(w==8||w==13)?w:0;
        if(action&&w!=13){
            if(!(l&0x40000000L))app_event(w);
            return 0;
        }
        if(action && (w!=13||!hp_edit_active())){
            if(!(held&action)&&!(l&0x40000000L)){taps|=action;record("Pocket VK",w);}
            held|=action;return 0;
        }
        if(!(l&0x40000000L)&&w>=0x70)record("Other special VK",w);
        w=pocket_key(w);
        if(w==76&&!hp_edit_active()&&!(l&0x40000000L))taps|=16384;
        unsigned bit=keymask(w);
        if(bit && !(l & 0x40000000L)){taps|=bit;if(bit&30)arrows++;}
        hp_key_event((unsigned)w,0);return 0;}
    if(m==0x102){if(w&&w==pendingControl){pendingControl=0;return 0;}hp_key_event((unsigned)w,1);return 0;}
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
extern H GetModuleHandleW(const W*);
// All shell calls resolved at run time to keep HPC independent of AYGSHELL.
static H shell,bar;
static int full,hidden;
static int (*shfs)(H,D),(*visible)(H),(*moveWindow)(H,int,int,int,int,int);
static H (*findWindow)(const W*,const W*);
static int pref_used;
static int (*assoc)(u8,H),(*sipShow)(D),(*sipInfo)(void*),(*sipPref)(H,int);
static int (*zorder)(H,H,int,int,int,int,unsigned);
static unsigned boundKeys;
int pocket_sip_left;
typedef struct {D size,flags;long desktop[4],rect[4];D len;H data;} SipInfo;
static void sip_off(void){
 if(!pocket_sip_left)return;
 pocket_sip_left=0;
 if(pref_used&&sipPref)sipPref(win,1);else if(sipShow)sipShow(0);
 if(full&&zorder)zorder(win,(H)-1,0,0,0,0,0x13);
 repaint=1;trace("SIP hidden");
}
static unsigned sipStarted;
static void sip_measure(void){
 if(!sipInfo)return;
 SipInfo info={0};info.size=sizeof info;
 if(sipInfo(&info) && (info.flags&1) && info.rect[1]>100 && info.rect[1]<320)
    pocket_sip_left=320-info.rect[1];
}
void pocket_keyboard(void){
 if(pocket_sip_left){sip_off();return;}
 if(zorder)zorder(win,(H)-2,0,0,0,0,0x13);
 int ok=sipShow&&sipShow(1)==1;
 pref_used=!ok;
 if(!ok&&sipPref)ok=sipPref(win,0)==1;
 record("SIP requested",ok);
 if(!ok){
    if(zorder)zorder(win,(H)-1,0,0,0,0,0x13);
    hp_notice("SIP UNAVAILABLE");return;
 }
 pocket_sip_left=88;sipStarted=clock_ms();sip_measure();
 record("SIP inset",pocket_sip_left);repaint=1;
}
static void bind_buttons(int start){
 if(!assoc)return;
 unsigned mask=0;
 for(unsigned i=0;i<4;i++){
    if(!start && !(boundKeys&(1u<<i)))continue;
    int ok=assoc(0xc1+i,start?win:0);
    if(ok)mask|=1u<<i;
    if(start){record("App key",0xc1+i);record("Associated",ok);}
 }
 boundKeys=start?mask:0;
 record(start?"App keys bound mask":"App keys released mask",mask);
}
static void pocket_init(void){
 
 H c=GetModuleHandleW(S("coredll.dll"));
 shell=LoadLibraryW(S("aygshell.dll"));
 if(shell)shfs=GetProcAddressW(shell,S("SHFullScreen"));
 if(shell){
    assoc=GetProcAddressW(shell,S("SHSetAppKeyWndAssoc"));
    sipPref=GetProcAddressW(shell,S("SHSipPreference"));
 }
 sipShow=GetProcAddressW(c,S("SipShowIM"));
 sipInfo=GetProcAddressW(c,S("SipGetInfo"));
 zorder=GetProcAddressW(c,S("SetWindowPos"));
 record("SHSetAppKeyWndAssoc available",assoc!=0);
 record("SipShowIM available",sipShow!=0);
 record("SHSipPreference available",sipPref!=0);
 record("Brightness",pocket_light);
 findWindow=GetProcAddressW(c,S("FindWindowW"));
 visible=GetProcAddressW(c,S("IsWindowVisible"));
 moveWindow=GetProcAddressW(c,S("MoveWindow"));
}
static void fullscreen(int active){
 if(active==full)return;
 full=active;
 if(active){
  bar=findWindow?findWindow(S("HHTaskBar"),0):0;
  hidden=bar&&visible&&visible(bar);
  if(shfs)shfs(win,0x2a);
  if(hidden&&visible(bar))ShowWindow(bar,0);
  if(moveWindow)moveWindow(win,0,0,240,320,1);
  repaint=1;
 }else{
  if(shfs)shfs(win,0x15);
  if(hidden&&bar&&!visible(bar))ShowWindow(bar,8);
  hidden=0;bar=0;
 }
}

static int gxInput;static unsigned polled;
static int (*openKeys)(void),(*closeKeys)(void);
static void pocket_focus(int on){
    if(on==full)return;
    if(!on){bind_buttons(0);sip_off();polled=0;pendingControl=0;}
    if(!on&&gxInput){gxInput=0;closeKeys();}
    fullscreen(on);
    if(on){
        if(openKeys&&closeKeys)gxInput=openKeys();
        record("GXOpenInput",gxInput);bind_buttons(1);
        record("SHFullScreen available",shfs!=0);
        record("Taskbar was visible",hidden);
    }
}
void pocket_release(void){pocket_focus(0);}
#include "status.h"
int hp_video_start(void){
 hp_w=320;hp_h=240;
 record("Screen width",hp_w);record("Screen height",hp_h);checkpoint("Create window");
 if(GetSystemMetrics(0)!=240||GetSystemMetrics(1)!=320)return 0;
 pocket_init();
 gx=LoadLibraryW(S("gx.dll"));
 if(gx){openKeys=GX(GXOpenInput,"YAHXZ");closeKeys=GX(GXCloseInput,"YAHXZ");}
 trace("Pocket PC 240x320 / POP18 rotation");
 WC wc={0,wndproc,0,0,hp_instance,0,0,0,0,S("OpenTTD_PPC_P02")};
 if(!RegisterClassW(&wc)){record("RegisterClass error",GetLastError());return 0;}
 win=CreateWindowExW(8,wc.name,S("OpenTTD ARM"),0x90000000u,0,0,240,320,0,0,hp_instance,0);
 if(!win){record("CreateWindow error",GetLastError());return 0;}
 ShowWindow(win,5);UpdateWindow(win);pocket_focus(1);screen=GetDC(win);if(!screen)return 0;
 memdc=CreateCompatibleDC(screen);if(!memdc)return 0;
 depth=GetDeviceCaps(screen,12);record("Display bpp",depth);
 bmi.size=40;bmi.w=240;bmi.h=320;bmi.planes=1;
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
 if(GetForegroundWindow()!=win){pocket_focus(0);if(!inactive){pause_metrics();stopgx();checkpoint("Lost focus");inactive=1;}return 32768;}
 pocket_focus(1);if(inactive){trace("Focus restored");inactive=0;repaint=1;}
 if(pocket_sip_left){
    if(!hp_edit_active())sip_off();
    else if(sipStarted && clock_ms()-sipStarted>350){
        int old=pocket_sip_left;sipStarted=0;sip_measure();
        if(old!=pocket_sip_left){extern void pocket_edit_refresh(void);pocket_edit_refresh();}
    }
 }
 unsigned mask=0;
 for(unsigned i=0;i<4;i++)if(key(0xc1+i)){
    mask|=1u<<i;
    if(!(polled&(1u<<i)))app_event(0xc1+i);
 }
 polled=mask;latched|=taps;taps=0;
 if((latched&16384)&&!hp_edit_active()){
  static char name[16];const char*n=log_file();int i=0;while(n[i]&&n[i]!='.'&&i<14){name[i]=n[i];i++;}name[i]=0;
  stats();reset_clock=1;hp_notice(log_mark()?name:"LOG WRITE FAILED");notice_until=clock_ms()+3000;
 }
 latched&=~16384u;
    return (latched&~8192u)|(key(27)?262144:0)|(key(40)?2:0)|(key(38)?4:0)|(key(37)?8:0)|(key(39)?16:0)|(key(32)?32:0)|(key('X')?256:0)|(key('D')?512:0)|(key('F')?1024:0);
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
  if(!BitBlt(screen,y,320-x-w,h,w,memdc,y,320-x-w,0xcc0020)){if(++failures<=3)record("BitBlt failed",GetLastError());repaint=1;}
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
 extern void hp_audio_report(void);pocket_focus(0);stats();hp_audio_report();log_memory();stopgx();if(gx)FreeLibrary(gx);
 if(oldbmp)SelectObject(memdc,oldbmp);if(dib)DeleteObject(dib);if(memdc)DeleteDC(memdc);if(screen)ReleaseDC(win,screen);if(win)DestroyWindow(win);if(shell)FreeLibrary(shell);
}
