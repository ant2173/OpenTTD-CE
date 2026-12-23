/* Host-only display state tests, built with function section GC. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HP2D_H
static unsigned fb[76800],now;
static unsigned char dibbuf[153600],src[153600],pal[768];
static int fg=1,aligned=1,layout=1,busy,kernel,pressed,blits;
#define VRAM ((volatile unsigned char*)fb)
#define LCDREG(x) (busy)
static int bits=8,bad;
#define hp_layout16() (layout)
#define hp_layout() (layout)
int SetKMode(int v){int old=kernel;kernel=v;return old;}
#include "src/ce_video.c"
unsigned long clock_ms(void){return now;}
H GetForegroundWindow(void){return fg?win:0;}
int ClientToScreen(H h,void*p){return aligned;}
int GetDeviceCaps(H h,int i){return bits;}
B BitBlt(H h,int x,int y,int w,int ht,H b,int l,int t,D mode){
    assert(!kernel);blits++;
    for(int i=0;i<ht;i++)for(int j=0;j<w;j++){
        unsigned c=pixels[(239-i-t)*640+l+j],off=(y+i)*640+x+j;
        if(bits==8)VRAM[off]=c;
        else ((volatile W*)fb)[off]=bad?0:((c>>5)*31/7<<11)|(((c>>2)&7)*63/7<<5)|((c&3)*31/3);
    }
    return 1;
}
B PeekMessageW(void*a,H b,unsigned c,unsigned d,unsigned e){return 0;}
B TranslateMessage(const void*p){return 0;}
long DispatchMessageW(const void*p){return 0;}
short GetAsyncKeyState(int k){return k=='V'&&pressed?-32768:0;}
int hp_edit_active(void){return 0;}
void trace(const char*s){}
void record(const char*s,unsigned n){}
void hp_pointer_event(unsigned m,int x,int y){}
void hp_key_event(unsigned w,unsigned c){}
long DefWindowProcW(H h,unsigned m,D w,long l){return 0;}
static void frame(unsigned delta){now+=delta;hp_video_frame(src,pal);assert(!kernel);}
static void toggle(void){pressed=1;hp_video_poll();pressed=0;hp_video_poll();}
int main(void){
    win=fb;pixels=dibbuf;pal[3]=255;src[153599]=1;
    try_direct();frame(0);assert(direct&&VRAM[153599]==224);
    busy=16;frame(30);assert(direct&&stalled&&!gdi_frames);
    VRAM[153599]=0;busy=0;frame(40);assert(VRAM[153599]==224&&!stalled);
    now=~0u-100;layout=0;frame(0);frame(240);assert(!direct&&gdi_frames==1);
    layout=1;frame(801);assert(direct);
    int prev=blits;fg=0;frame(60);assert(!direct&&prev==blits);
    fg=1;frame(60);assert(direct);
    aligned=0;frame(30);frame(230);assert(!direct);
    aligned=1;frame(801);assert(direct);
    toggle();frame(2000);assert(manual_gdi&&!direct);
    toggle();frame(30);assert(direct&&!manual_gdi);
    layout=0;try_direct();frame(1300);assert(!direct);
    layout=1;frame(1300);assert(direct);
    wndproc(win,0x100,37,0);wndproc(win,0x101,37,0);
    assert(hp_video_poll()==2);assert(hp_video_poll()==0);
    layout=1;bits=16;approved16=0;try_direct();assert(!direct);
    bad=1;toggle();assert(manual_gdi&&!direct);
    bad=0;toggle();assert(direct);frame(1200);
    assert(((W*)fb)[153599]==0xf800);
    src[2048]=1;hp_dirty(128,3,1,1);frame(10);assert(((W*)fb)[2048]==0xf800);
    toggle();frame(1300);assert(!direct);
    prev=blits;frame(10);assert(blits==prev);
    src[2048]=0;hp_dirty(128,3,1,1);frame(10);
    assert(small_blits&&((W*)fb)[2048]==0);
    hp_status("SAVING GAME",3);frame(10);
    for(unsigned i=0;i<153600;i++)assert(((W*)fb)[i]==(src[i]?0xf800:0));
    puts("Display recovery, progress, tap, RGB565 and partial GDI PASS");
}
