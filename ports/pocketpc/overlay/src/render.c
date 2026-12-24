#include "stdafx.h"
#include "openttd.h"
#include "sound.h"
#include "variables.h"
#include "functions.h"
#include "gfx.h"
#include "window.h"
#include "viewport.h"
#include "spritecache.h"
#include "table/sprites.h"
extern void GameLoop(void),InputLoop(void),SwitchMode(int),ShowSelectGameWindow(void);
extern void trace(const char*);
extern void record(const char*,unsigned);
extern void fatal(const char*);
extern unsigned heap_report(void);
extern unsigned long clock_ms(void);
extern void CSleep(int);
extern void hp_progress(unsigned);
extern void report(void);
extern unsigned hp_vehicle_hash(void);
extern int hp_video_start(void);
extern unsigned hp_video_poll(void);
extern void hp_video_frame(const unsigned char*,const unsigned char*);
extern void hp_video_stop(void);
enum{ K_QUIT=1,K_LEFT=2,K_RIGHT=4,K_UP=8,K_DOWN=16,K_PAUSE=32,K_MENU=64,K_NEW=128,K_TRANS=256,K_DETAIL=512,K_FULL=1024,K_ESC=2048 };
int hp_menu_visible=1;
int hp_w=320,hp_h=240;
static byte pixels[320*240] __attribute__((aligned(8)));
typedef struct {unsigned type;int x,y;} Event;
static Event queue[64];static unsigned qcount;
void hp_pointer_event(unsigned type,int x,int y){
    if(type==0 && qcount && queue[qcount-1].type==0){queue[qcount-1].x=x;queue[qcount-1].y=y;return;}
    if(qcount<64){queue[qcount].type=type;queue[qcount].x=x;queue[qcount++].y=y;}
}
void hp_key_event(unsigned k,unsigned character){
    /* Native arrow and special diagnostic hotkeys are polled independently.
       Forward printable characters for query/edit fields. */
    if(qcount<64){queue[qcount].type=character?11:10;queue[qcount].x=k;queue[qcount++].y=0;}
}
extern bool hp_pan_target(Window*,int,int),hp_close_top(void);
extern void hp_pan_move(Window*,int,int);
static int pan_pending,pan_active,pan_x,pan_y,pan_last_x,pan_last_y;
static WindowClass pan_class; static WindowNumber pan_num;
int hp_edit_active(void){return FindWindowById(WC_QUERY_STRING,0)!=NULL || FindWindowById(WC_SAVELOAD,0)!=NULL;}
void pocket_edit_refresh(void){
    InvalidateWindowClasses(WC_QUERY_STRING);
    InvalidateWindowClasses(WC_SAVELOAD);
}
static void process_events(void){
    for(unsigned i=0;i<qcount;i++){
        Event *e=&queue[i];
        if(e->type>=10){
            unsigned k=(unsigned)e->x;
            if(e->type==11 && (k==8||k==13) && hp_edit_active()){_pressed_key=(k==8?WKC_BACKSPACE:WKC_RETURN)<<16;}else if(e->type==11 && k==21 && hp_edit_active()){_pressed_key=(WKC_CTRL|'U')<<16;}else if(e->type==11 && k>=32 && k<127){
                if(FindWindowById(WC_QUERY_STRING,0)!=NULL || FindWindowById(WC_SAVELOAD,0)!=NULL)_pressed_key=(k<<16)|k;
            }else if(e->type==10){
                unsigned key=0;if(k==8)key=WKC_BACKSPACE;else if(k==13)key=WKC_RETURN;else if(k==46)key=WKC_DELETE;else if(hp_edit_active()){if(k==37)key=WKC_LEFT;else if(k==39)key=WKC_RIGHT;else if(k==36)key=WKC_HOME;else if(k==35)key=WKC_END;}
                if(key)_pressed_key=key<<16;
            }
            if(_pressed_key)InputLoop();
            continue;
        }
        int x=e->x,y=e->y;if(x<0)x=0;if(x>(hp_w-1))x=(hp_w-1);if(y<0)y=0;if(y>(hp_h-1))y=(hp_h-1);
        _cursor.delta.x+=x-_cursor.pos.x;_cursor.delta.y+=y-_cursor.pos.y;
        _cursor.pos.x=x;_cursor.pos.y=y;_cursor.dirty=true;
        if(e->type==1){
            Window*w=FindWindowFromPt(x,y);
            if(hp_pan_target(w,x,y)){
                pan_pending=1;pan_active=0;pan_x=pan_last_x=x;pan_y=pan_last_y=y;
                pan_class=w->window_class;pan_num=w->window_number;
                _cursor.delta.x=_cursor.delta.y=0;continue;
            }
        }
        if(pan_pending && (e->type==0||e->type==2)){
            Window*w=FindWindowById(pan_class,pan_num);
            if(w && (pan_active || abs(x-pan_x)+abs(y-pan_y)>=7)){
                if(!pan_active){w=BringWindowToFrontById(pan_class,pan_num);pan_active=1;trace("Window pan");}
                hp_pan_move(w,x-pan_last_x,y-pan_last_y);
                pan_last_x=x;pan_last_y=y;
            }
            if(e->type==2){
                if(!pan_active && w){
                    _cursor.pos.x=pan_x;_cursor.pos.y=pan_y;
                    _left_button_down=true;_left_button_clicked=false;InputLoop();
                    _left_button_down=false;_left_button_clicked=false;InputLoop();
                }
                pan_pending=pan_active=0;
            }
            _cursor.delta.x=_cursor.delta.y=0;continue;
        }
        if(e->type==1){_left_button_down=true;_left_button_clicked=false;}
        if(e->type==2){_left_button_down=false;_left_button_clicked=false;}
        if(e->type==4){_right_button_down=true;_right_button_clicked=true;}
        if(e->type==5)_right_button_down=false;
        InputLoop();_cursor.delta.x=_cursor.delta.y=0;
    }
    qcount=0;
}
static void paint(void){_cur_dpi=&_screen;UpdateWindows();}
int run_render(void){
    Window*w=FindWindowById(WC_MAIN_WINDOW,0);
    if(!w||!w->viewport)fatal("No title viewport");
    _screen.dst_ptr=pixels;_screen.left=_screen.top=0;_screen.pitch=_screen.width=hp_w;_screen.height=hp_h;_screen.zoom=0;
    _cur_dpi=&_screen;
    ViewPort*vp=w->viewport;
    vp->left=vp->top=0;vp->width=hp_w;vp->height=hp_h;
    vp->virtual_left=_saved_scrollpos_x;vp->virtual_top=_saved_scrollpos_y;
    if(vp->zoom>2)vp->zoom=0;
    vp->virtual_width=hp_w<<vp->zoom;vp->virtual_height=hp_h<<vp->zoom;
    _cursor.pos.x=hp_w/2;_cursor.pos.y=hp_h/2;_cursor.visible=false;_cursor.dirty=true;SetMouseCursor(SPR_CURSOR_MOUSE);
    trace("Begin first opaque GUI frame");

    memset(pixels,0,sizeof pixels);MarkWholeScreenDirty();paint();
    record("Heap peak bytes",heap_report());trace("First original UI frame rendered");

    hp_video_frame(pixels,(const byte*)_cur_palette);trace("First frame presented");
    unsigned prev_keys=0,full=0;
    unsigned due=(unsigned)clock_ms();
    while(!_exit_game){
        unsigned k=hp_video_poll();if(k&K_QUIT)break;
        if(k&32768){prev_keys=0;qcount=0;_dirkeys=0;CSleep(50);continue;}
#ifndef HP_HOST_TEST
        extern int hp_resume_clock(void);
        extern void hp_phase_times(unsigned,unsigned,unsigned,int);
        if(hp_resume_clock())due=clock_ms();
        unsigned logic_start=clock_ms();
#endif
        unsigned trigger=k&~prev_keys;prev_keys=k;
        /* Bound catch-up after an expensive present. Never skip a simulation step. */
#ifdef HP_HOST_TEST
        unsigned batch=2;
#else
        int late=(int)(logic_start-due);
        if(late>180){due=logic_start;late=0;}
        unsigned batch=1;
        if(!trigger&&!qcount&&!_switch_mode)
            batch+=(late>=30)+(late>=60)+(late>=90);
#endif
        int editing=hp_edit_active();
        process_events();
        if(trigger&262144){
            if(!hp_close_top())ResetObjectToPlace();
            MarkWholeScreenDirty();
        }
        if(editing||hp_edit_active()){trigger&=K_ESC; k&=K_ESC;}
        if(trigger&196608){extern void pocket_turn(int);pocket_turn(trigger&65536?-1:1);}
#ifndef HP_HOST_TEST
        if(k&4096){
            extern void hp_sound_volume(unsigned);
            msf.effect_vol=msf.effect_vol?0:100;
            hp_sound_volume(msf.effect_vol);InvalidateWindowClasses(WC_MUSIC_WINDOW);
        }
#endif
        if(trigger&K_ESC){if(!hp_close_top())break;MarkWholeScreenDirty();}
        if(trigger&K_MENU && _game_mode==GM_MENU){
            hp_menu_visible^=1;
            if(hp_menu_visible){if(!FindWindowById(WC_SELECT_GAME,0))ShowSelectGameWindow();}
            else DeleteWindowById(WC_SELECT_GAME,0);
            MarkWholeScreenDirty();trace(hp_menu_visible?"Title menu shown":"Title menu hidden");
        }
        if(trigger&K_NEW && _game_mode==GM_MENU){extern void ShowNewGameSettings(void);ShowNewGameSettings();}
        if((trigger&K_PAUSE)&&_game_mode==GM_NORMAL){_pause=_pause?0:1;MarkWholeScreenDirty();}
        if(trigger&K_TRANS){_display_opt^=DO_TRANS_BUILDINGS;MarkWholeScreenDirty();record("Transparency enabled",(_display_opt&DO_TRANS_BUILDINGS)!=0);trace("Display option changed");}
        if(trigger&K_DETAIL){_display_opt^=DO_FULL_DETAIL;MarkWholeScreenDirty();trace("Detail changed");}
        if(trigger&K_FULL){full^=1;MarkWholeScreenDirty();trace(full?"Full redraw":"Dirty redraw");}
        _dirkeys=((k&K_LEFT)?1:0)|((k&K_UP)?2:0)|((k&K_RIGHT)?4:0)|((k&K_DOWN)?8:0);
        if(_game_mode==GM_MENU && _dirkeys){
            w=FindWindowById(WC_MAIN_WINDOW,0);
            if(w&&w->viewport){WP(w,vp_d).scrollpos_x+=(((k&K_RIGHT)!=0)-((k&K_LEFT)!=0))*16;WP(w,vp_d).scrollpos_y+=(((k&K_DOWN)!=0)-((k&K_UP)!=0))*16;}
        }
        unsigned mode_before=_game_mode;
        if(_switch_mode==SM_NEWGAME||_switch_mode==SM_EDITOR){extern void hp_status(const char*,unsigned);hp_status("GENERATING WORLD",1);trace("Generating new world");_cursor.visible=false;}
        for(unsigned i=0;i<batch&&!_exit_game;i++){
            GameLoop();due+=30;
            _cursor.delta.x=_cursor.delta.y=0;
        }
        if(mode_before!=_game_mode){
            record("Game mode",_game_mode);record("Map X",MapSizeX());record("Map Y",MapSizeY());
            record("Heap peak bytes",heap_report());trace("Mode changed");
            _cursor.visible=false;MarkWholeScreenDirty();
        }
        if(full)MarkWholeScreenDirty();
#ifndef HP_HOST_TEST
        unsigned paint_start=clock_ms();
#endif
        paint();
#ifndef HP_HOST_TEST
        hp_phase_times(paint_start-logic_start,(unsigned)clock_ms()-paint_start,batch,_dirkeys!=0);
#endif
        hp_video_frame(pixels,(const byte*)_cur_palette);
        unsigned now=(unsigned)clock_ms();
        if(mode_before!=_game_mode)due=now;
        int delay=(int)(due-now);
        if(delay>0)CSleep(delay);
    }
    hp_video_stop();trace("RENDER EXIT");report();
    return 0;
}

/* Host-only roundtrip diagnostics. Not linked into CE executable. */
#ifdef HP_HOST_TEST
#include "saveload.h"
#include "player.h"
extern const char*data_path(void);
void hp_zoom_test(void){Window*w=FindWindowById(WC_MAIN_WINDOW,0);ViewPort*v=w->viewport;v->zoom=2;v->virtual_width=v->width*4;v->virtual_height=v->height*4;_display_opt&=~DO_FULL_DETAIL;MarkWholeScreenDirty();trace("Zoom 2 low detail");}
void hp_host_company(void){GetPlayer(0)->name_1=AllocateName("New Frenhill Transport",0);}
void hp_host_world(unsigned side){
    _patches.map_x=_patches.map_y=side;_switch_mode=SM_NEWGAME;
}
static unsigned map_hash(void){
    unsigned h=2166136261u;
    for(unsigned i=0;i<MapSize();i++){const byte *b=(const byte*)&_m[i];for(unsigned j=0;j<sizeof(Tile);j++)h=(h^b[j])*16777619u;}
    return h;
}
void hp_host_import(const char*path){
    extern bool SafeSaveOrLoad(const char *,int,int);
    if(!SafeSaveOrLoad(path,SL_LOAD,GM_NORMAL))fatal("PC import failed");
    record("Imported map checksum",map_hash());
    record("Imported map X",MapSizeX());record("Imported map Y",MapSizeY());
    record("Imported date",_date);record("Imported vehicle checksum",hp_vehicle_hash());
    _pause=0;_local_player=0;MarkWholeScreenDirty();
}
void hp_host_check(void){
    char path[260];snprintf(path,sizeof path,"%sSAVE3.SAV",_path.save_dir);
    unsigned h=map_hash(),date=_date,x=MapSizeX(),y=MapSizeY(),vehicles=hp_vehicle_hash();
    int64 money=GetPlayer(0)->money64;
    if(_game_mode!=GM_NORMAL || SaveOrLoad(path,SL_SAVE)!=SL_OK)fatal("Roundtrip save failure");
    _date+=100;GetPlayer(0)->money64-=12345;
    if(SaveOrLoad(path,SL_LOAD)!=SL_OK)fatal("Roundtrip load failure");
    record("Roundtrip map before",h);record("Roundtrip map after",map_hash());
    if(x!=MapSizeX()||y!=MapSizeY()||h!=map_hash()||date!=_date||vehicles!=hp_vehicle_hash()||money!=GetPlayer(0)->money64)
        fatal("Roundtrip data mismatch");
    trace("ROUNDTRIP PASS map/date/money/vehicle checksum");
    MarkWholeScreenDirty();
}
#endif
