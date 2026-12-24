#include "stdafx.h"
#include "openttd.h"
#include "functions.h"
#include "variables.h"
#include "gfx.h"
#include "tile.h"
#include "gfxinit.h"
#include "window.h"
#include "airport.h"
#include "ai/ai.h"
#include "saveload.h"
#include "vehicle.h"
#include "hal.h"
#include "video/null_v.h"
#include "sound/null_s.h"
#include "sound.h"
#include "music/null_m.h"
extern void LoadFromConfig(void),CheckConfig(void),InitializeLanguagePacks(void);
extern void InitWindowSystem(void),LoadStringWidthTable(void),InitializeGUI(void);
extern void GenerateWorld(int mode,uint x,uint y),SetDifficultyLevel(int,GameOptions*);
extern void StateGameLoop(void);
extern unsigned long clock_ms(void);
extern void trace(const char*);
extern void record(const char*,unsigned);
extern void fatal(const char*);
extern void report(void);
extern unsigned heap_report(void);
extern void platform_paths(void);
extern void hp_progress(unsigned);
extern int hp_loading_title;
static unsigned probe_serial, last_type_hash, last_all_hash;
extern void hp_title_read_report(void);
void hp_mapt_stream(uint32 h){
    if (!hp_loading_title) return;
    char b[100];
    snprintf(b,sizeof b,"MAPT decoded byte stream hash=%08x expected=f204f717",(unsigned)h);
    trace(b);
    if(h!=0xf204f717u)fatal("MAPT byte stream mismatch");
}
void hp_map_probe(const char*stage){
    if(!strcmp(stage,"AfterLoadGame entry") || !strncmp(stage,"After ",6))return;
    if(!_m || MapSizeX()!=256 || MapSizeY()!=256)return;
    unsigned h=2166136261u,all=2166136261u,n=0,first=0;
    for(unsigned i=0;i<MapSize();i++){
        const Tile*t=&_m[i];
        h=(h^t->type_height)*16777619u;
        all=(all^t->type_height)*16777619u;
        all=(all^t->m1)*16777619u;
        all=(all^t->m2)*16777619u;
        all=(all^t->m3)*16777619u;
        all=(all^t->m4)*16777619u;
        all=(all^t->m5)*16777619u;
        all=(all^t->extra)*16777619u;
        if((t->type_height>>4)>10){if(!n)first=i;n++;}
    }
    last_type_hash=h;last_all_hash=all;
    char line[256];
    snprintf(line,sizeof line,"%02u %s: T=%08x ALL=%08x invalid=%u first=%u raw3185=%02x",++probe_serial,stage,h,all,n,first,(unsigned)_m[3185].type_height);
    trace(line);
}
void hp_map_chunk(uint32 id){
    char label[32];
    snprintf(label,sizeof label,"chunk %c%c%c%c",(int)(id>>24)&255,(int)(id>>16)&255,(int)(id>>8)&255,(int)id&255);
    if(id!=0x4d415054u || !hp_loading_title) return;
    hp_map_probe(label);
    if(id==0x4d415054u && last_type_hash!=0xf204f717u)fatal("MAPT memory mismatch after verified stream");
}
void hp_tile_guard(unsigned tile,unsigned type){
    if(type>10){
        record("Invalid tile",tile);record("Invalid type",type);
        record("Invalid raw",_m[tile].type_height);
        hp_map_probe("Invalid tile detected");
        fatal("Invalid tile type; stopped before dispatch");
    }
}
unsigned hp_vehicle_hash(void){
    Vehicle*v;unsigned h=2166136261u;
    FOR_ALL_VEHICLES(v) if(v->type>=VEH_Train&&v->type<=VEH_Aircraft){
        h=(h^(unsigned)v->index)*16777619u;
        h=(h^(unsigned)v->x_pos)*16777619u;
        h=(h^(unsigned)v->y_pos)*16777619u;
        h=(h^(unsigned)v->tile)*16777619u;
    }
    return h;
}
static void snapshot(void){
    Vehicle*v;unsigned n[4]={0};
    FOR_ALL_VEHICLES(v) if(v->type>=VEH_Train&&v->type<=VEH_Aircraft) n[v->type-VEH_Train]++;
    record("Frame",_frame_counter);record("Date",_date);
    record("Train vehicles",n[0]);record("Road vehicles",n[1]);record("Ships",n[2]);record("Aircraft",n[3]);
    record("Vehicle position hash",hp_vehicle_hash());record("Heap peak bytes",heap_report());
}
int run_sim(void){
    char path[260];
    trace("OpenTTD 0.4.8 interactive engine ARM");
    extern int hp_video_start(void);
    extern void hp_status(const char*,unsigned);
    if(!hp_video_start())fatal("Video initialization failed");
    hp_status("STARTING OPENTTD",1);
    platform_paths();
    _game_mode=GM_MENU;
    _switch_mode=SM_NONE;
    _opt_ptr=&_opt_newgame;
    trace("Config defaults");
    LoadFromConfig();CheckConfig();
    _display_opt &= ~DO_TRANS_BUILDINGS;
    _patches.map_x=_patches.map_y=6;
    _opt_newgame.autosave=0;_patches.autosave_on_exit=false;
    msf.effect_vol=100;msf.music_vol=0;msf.playing=false;
    if(_opt_newgame.diff_level==9)SetDifficultyLevel(0,&_opt_newgame);
    hp_status("LANGUAGE",2); trace("Language");
    InitializeLanguagePacks();
    trace("Airport and AI");
    InitializeAirports();AI_Initialize();
    trace("Window system, null drivers");
    InitWindowSystem();
    extern int hp_w,hp_h; _cur_resolution[0]=hp_w;_cur_resolution[1]=hp_h;
    _video_driver=(HalVideoDriver*)&_null_video_driver;
    _sound_driver=(HalSoundDriver*)&_null_sound_driver;
    _music_driver=(HalMusicDriver*)&_null_music_driver;
    _video_driver->start(NULL);_sound_driver->start(NULL);_music_driver->start(NULL);
    hp_status("LOAD SPRITE INDICES",3); trace("Load sprite indices");
    _use_dos_palette=false;
    GfxLoadSprites();
    hp_status("LOAD FONT WIDTHS",4); trace("Load font widths");
    LoadStringWidthTable();InitializeGUI();
    hp_status("INITIALIZE ENGINE",5); trace("Initialize engine");
    GenerateWorld(GW_EMPTY,64,64);
    sprintf(path,"%sTITLE.DAT",_path.data_dir);
    hp_status("LOAD ORIGINAL TITLE SAVE",6); trace("Load original title save");
    unsigned long t=clock_ms();
    if(SaveOrLoad(path,SL_LOAD)!=SL_OK)fatal("Title load failed (no fallback)");
    hp_title_read_report();
    record("Load ms",(unsigned)(clock_ms()-t));
    _pause=0;_local_player=0;_opt.autosave=0;
    _display_opt &= ~DO_TRANS_BUILDINGS;
    _switch_mode_errorstr=INVALID_STRING_ID;
    record("Transparency enabled",(_display_opt & DO_TRANS_BUILDINGS)!=0);
    record("Map X",MapSizeX());record("Map Y",MapSizeY());
    if(MapSizeX()!=256||MapSizeY()!=256)fatal("Unexpected title map size");
    hp_map_probe("Before tick 1");
    if(last_type_hash!=0xcfbd0b67u || last_all_hash!=0xa375cc2cu)
        fatal("Map hash mismatch after old-save conversion");
    snapshot();
#ifndef HP_HOST_TEST
    extern void hp_sound_volume(unsigned);
    msf.effect_vol=100;hp_sound_volume(msf.effect_vol);
#endif
    { extern int run_render(void); return run_render(); }
}
