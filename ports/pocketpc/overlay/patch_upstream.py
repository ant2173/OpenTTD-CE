#!/usr/bin/env python3
"""Create temporary source copy for headless test, without changing simulation code."""
import pathlib,sys
p=pathlib.Path(sys.argv[1])
def patch(name, needle, replacement):
    f=p/name
    s=f.read_text(encoding="latin-1")
    assert s.count(needle)==1,(name,needle)
    f.write_text(s.replace(needle,replacement),encoding="latin-1")
patch("gfxinit.c","void GfxLoadSprites(void)\n{","void GfxLoadSprites(void)\n{\n#ifdef HP_HEADLESS\n\t/* Initialize vehicle/bridge/refit data without loading graphics. */\n\tif (_sprite_page_to_load != _opt.landscape) {\n\t\t_sprite_page_to_load = _opt.landscape;\n\t\tLoadNewGRF(SPR_OPENTTD_BASE + OPENTTD_SPRITES_COUNT, 0);\n\t}\n\treturn;\n#endif")
patch("spritecache.c","const void *GetRawSprite(SpriteID sprite)\n{","""const void *GetRawSprite(SpriteID sprite)
{
#ifdef HP_HEADLESS
    /* Geometry placeholder only: never render these bytes. */
    static const union { uint32 align; byte bytes[512]; Sprite meta; } empty = { .meta = {0, 1, 1, 0, 0} };
    return empty.bytes;
#endif""")
# Instrument only the diagnostic build; preserve original execution order.
f=p/"openttd.c"
s=f.read_text(encoding="latin-1")
start=s.index("void StateGameLoop(void)\n{")
end=s.index("\nstatic void DoAutosave",start)
fn=s[start:end]
for name in ("AnimateAnimatedTiles","IncreaseDate","RunTileLoop","CallVehicleTicks","CallLandscapeTick","AI_RunGameLoop","CallWindowTickEvent","NewsLoop"):
    fn=fn.replace(name+"();", 'hp_phase("'+name+'"); '+name+"();")
fn=fn.replace("if (_pause) return;","if (_pause) return;\n\thp_phase(\"StateGameLoop enter\");")
fn=fn.replace("_current_player = p;","_current_player = p;\n\t\thp_phase(\"StateGameLoop done\");")
s=s[:start]+"extern void hp_phase(const char*);\n"+fn+s[end:]
f.write_text(s,encoding="latin-1")
# Detailed vehicle checkpoints only during first two frames. Log index and type
# before dispatch, so the last marker survives if a callback never returns.
f=p/"vehicle.c"
s=f.read_text(encoding="latin-1")
needle="_vehicle_tick_procs[v->type - 0x10](v);"
assert s.count(needle)==1
s=s.replace(needle,'hp_vehicle((unsigned)v->index,(unsigned)v->type,(unsigned)v->tile);\n\t\t\t'+needle)
s=s.replace("void CallVehicleTicks(void)\n{","extern void hp_vehicle(unsigned,unsigned,unsigned);\nextern void hp_phase(const char*);\nvoid CallVehicleTicks(void)\n{")
needle="v = _first_veh_in_depot_list;\n\twhile (v != NULL)"
assert s.count(needle)==1
s=s.replace(needle,'hp_phase("Vehicle depot list");\n\t'+needle)
f.write_text(s,encoding="latin-1")
f=p/"landscape.c"
s=f.read_text(encoding="latin-1")
s=s.replace("void RunTileLoop(void)\n{","extern void hp_tile(unsigned,unsigned);\nextern void hp_phase(const char*);\nvoid RunTileLoop(void)\n{")
needle="_tile_type_procs[GetTileType(tile)]->tile_loop_proc(tile);"
assert s.count(needle)==1
s=s.replace(needle,"hp_tile((unsigned)tile,(unsigned)GetTileType(tile));\n\t\t"+needle)
for name in ("Town","Trees","Station","Industry","Players","Train"):
    needle="\tOnTick_"+name+"();"
    assert s.count(needle)==1
    s=s.replace(needle,'\thp_phase("OnTick_'+name+'");\n'+needle)
f.write_text(s,encoding="latin-1")
# Check map at each save chunk, then during the old-save upgrade pipeline.
f=p/"saveload.c"
s=f.read_text(encoding="latin-1")
needle="\t\tSlLoadChunk(ch);"
assert s.count(needle)==1
s=s.replace(needle,needle+"\n\t\t{ extern void hp_map_chunk(uint32); hp_map_chunk(id); }")
f.write_text(s,encoding="latin-1")
f=p/"openttd.c"
s=f.read_text(encoding="latin-1")
start=s.index("bool AfterLoadGame(void)\n{")
fn=s[start:]
fn=fn.replace("Window *w;",'extern void hp_map_probe(const char*);\n\tWindow *w;',1)
fn=fn.replace("Player *p;","Player *p;\n\thp_map_probe(\"AfterLoadGame entry\");",1)
for needle,marker in [
 ("GfxLoadSprites();","After graphics reset"),
 ("ConnectMultiheadedTrains();","After train conversion"),
 ("InitializeLandscapeVariables(true);","After landscape initialization"),
 ("AfterLoadVehicles();","After vehicle conversion"),
 ("UpdateAllSignVirtCoords();","After towns and stations"),
 ("SetupColorsAndInitialWindow();","After window setup"),
 ("if (CheckSavegameVersionOldStyle(4, 3)) UpdateVoidTiles();","After void tile conversion"),
 ("if (CheckSavegameVersionOldStyle(5, 1)) UpdateOilRig();","After oilrig conversion"),
 ("FOR_ALL_PLAYERS(p) p->avail_railtypes = GetPlayerRailtypes(p->index);","AfterLoadGame complete")]:
    assert fn.count(needle)==1,(needle,fn.count(needle))
    fn=fn.replace(needle,needle+'\n\thp_map_probe("'+marker+'");',1)
s=s[:start]+fn;f.write_text(s,encoding="latin-1")
f=p/"landscape.c"
s=f.read_text(encoding="latin-1")
needle="\t\thp_tile((unsigned)tile,(unsigned)GetTileType(tile));\n\t\t_tile_type_procs[GetTileType(tile)]->tile_loop_proc(tile);"
assert s.count(needle)==1
s=s.replace(needle,"""\t\t{ extern void hp_tile_guard(unsigned,unsigned);
          unsigned type = GetTileType(tile);
          hp_tile((unsigned)tile,type);
          hp_tile_guard((unsigned)tile,type);
          _tile_type_procs[type]->tile_loop_proc(tile);
          hp_tile_guard((unsigned)tile,GetTileType(tile));
        }""")
f.write_text(s,encoding="latin-1")
# Stage02F: eliminate the 4 KiB MAPT stack buffer and keep the other
# map loaders' working arrays <=256 bytes. Preserve legacy field decoding.
f=p/"misc.c"
s=f.read_text(encoding="latin-1")
start=s.index("static void Load_MAPT(void)")
end=s.index("\nstatic void Save_MAPT",start)
s=s[:start]+"""static void Load_MAPT(void)
{
    uint i, size = MapSize();
    uint32 hash = 2166136261u;
    extern void hp_mapt_stream(uint32);
    for (i = 0; i != size; i++) {
        byte b = (byte)SlReadByte();
        hash = (hash ^ b) * 16777619u;
        _m[i].type_height = b;
    }
    hp_mapt_stream(hash);
}
"""+s[end:]
for name,cap in (("MAP1",4096),("MAP2",4096),("MAP3",4096),("MAP4",4096),("MAP5",4096),("MAPE",1024)):
    start=s.index("static void Load_"+name+"(void)")
    end=s.index("\nstatic void Save_"+name,start)
    fn=s[start:end]
    assert fn.count("buf[%d]"%cap)==1
    s=s[:start]+fn.replace("buf[%d]"%cap,"buf[128]")+s[end:]
f.write_text(s,encoding="latin-1")
patch("saveload.c","\treturn fread(_sl.buf, 1, LZO_SIZE, _sl.fh);",
      "\t{ extern unsigned hp_title_read(FILE*, unsigned char*, unsigned);\n"
      "\t  return hp_title_read(_sl.fh, _sl.buf, LZO_SIZE); }")
patch("saveload.c","\t_sl.buf = _sl.buf_ori =(byte*)malloc(LZO_SIZE);\n\treturn true;",
      "\t_sl.buf = _sl.buf_ori =(byte*)malloc(LZO_SIZE);\n\treturn _sl.buf != NULL;")
# Stage03: retain native OpenTTD sprite pipeline, move viewport scratch off CE stack.
patch("viewport.c","\tbyte mem[VIEWPORT_DRAW_MEM];\n\tParentSpriteToDraw *parent_list[6144];",
      "\tstatic union { uint32 align; byte bytes[VIEWPORT_DRAW_MEM]; } scratch;\n"
      "\tstatic ParentSpriteToDraw *parent_list[6144];\n"
      "\t#define mem scratch.bytes")
patch("viewport.c","\t_cur_dpi = old_dpi;\n}\n\n// Make sure we don't draw", 
      "\t_cur_dpi = old_dpi;\n\t#undef mem\n}\n\n// Make sure we don't draw")
patch("spritecache.c","#define SPRITE_CACHE_SIZE 1024*1024","#define SPRITE_CACHE_SIZE (512*1024)")
patch("spritecache.c","\tif (_spritecache_ptr == NULL) _spritecache_ptr = malloc(SPRITE_CACHE_SIZE);",
      "\tif (_spritecache_ptr == NULL) _spritecache_ptr = malloc(SPRITE_CACHE_SIZE);\n"
      "\tif (_spritecache_ptr == NULL) error(\"No sprite cache memory\");")
# Trace sprite file open/scan. Ensure truncated files cannot cause endless indexing.
patch("gfxinit.c","\tFioOpenFile(file_index, filename);",
      "\tFioOpenFile(file_index, filename);") if False else None
f=p/"gfxinit.c"
s=f.read_text(encoding="latin-1").replace("\tFioOpenFile(file_index, filename);","\t{ extern void trace(const char*); trace(filename); }\n\tFioOpenFile(file_index, filename);")
f.write_text(s,encoding="latin-1")
# Sprite file readers: reject real EOF rather than interpreting stale data.
patch("fileio.c","static Fio _fio;","static Fio _fio;\nstatic uint _fio_valid;")
patch("fileio.c","\t\tfread(_fio.buffer = _fio.buffer_start, 1, FIO_BUFFER_SIZE, _fio.cur_fh);",
      "\t\t_fio_valid = fread(_fio.buffer = _fio.buffer_start, 1, FIO_BUFFER_SIZE, _fio.cur_fh);")
patch("fileio.c","\treturn *_fio.buffer++;","\tif ((uint)(_fio.buffer-_fio.buffer_start) >= _fio_valid) error(\"Unexpected end of sprite file\");\n\treturn *_fio.buffer++;")
patch("fileio.c","\tfread(ptr, 1, size, _fio.cur_fh);","\tif (fread(ptr, 1, size, _fio.cur_fh) != size) error(\"Short sprite block read\");")

# FAT16 8.3 resource names. Identical asset contents.
patch("gfxinit.c", '\"trkfoundw.grf\"', '\"trkfound.grf\"')
f=p/"table/files.h"
s=f.read_text(encoding="latin-1").replace("nsignalsw.grf","nsignal.grf")
f.write_text(s,encoding="latin-1")
# Stage04: use existing window and input engine. Keep unsupported disk UI out
# of this revision, and bound generation to handheld-friendly 64/128 maps.
patch("intro_gui.c","\t\tcase 2: AskForNewGameToStart(); break;",
      "\t\tcase 2: _switch_mode = SM_NEWGAME; break;")
patch("intro_gui.c","static const StringID mapsizes[] = {STR_64, STR_128, STR_256, STR_512, STR_1024, STR_2048, INVALID_STRING_ID};",
      "static const StringID mapsizes[] = {STR_64, STR_128, INVALID_STRING_ID};")
patch("openttd.c","\tcase SM_NEWGAME: /* New Game --> 'Random game' */",
      "\tcase SM_NEWGAME: /* New Game --> 'Random game' */\n"
      "\t\tif (_patches.map_x > 7) _patches.map_x = 7;\n"
      "\t\tif (_patches.map_y > 7) _patches.map_y = 7;\n"
      "\t\t_opt_newgame.autosave = 0;")
# Title reload still uses exactly the verified title stream.
patch("openttd.c",'sprintf(filename, "%sopntitle.dat",  _path.data_dir);',
      'sprintf(filename, "%sTITLE.DAT",  _path.data_dir);\n'
      '\t{ extern void hp_title_reset(void); hp_title_reset(); }')
# User can return to the title even after generating a map, and this title
# has no proprietary save/load UI yet.
patch("misc_gui.c","void ShowSaveLoadDialog(int mode)\n{",
      "void ShowSaveLoadDialog(int mode)\n{\n"
      "\t{ extern void trace(const char*); trace(\"Save/load UI disabled in Stage04\"); }\n\treturn;")
# No title logo when user toggles the menu off for the panorama benchmark.
patch("main_gui.c","\t\tif (_game_mode == GM_MENU) {\n\t\t\toff_x = _screen.width / 2;",
      "\t\t{ extern int hp_menu_visible;\n\t\tif (_game_mode == GM_MENU && hp_menu_visible) {\n\t\t\toff_x = _screen.width / 2;")
patch("main_gui.c","\t\t\t*/\n\t\t}\n\t\tbreak;\n\n\tcase WE_KEYPRESS:",
      "\t\t\t*/\n\t\t}\n\t\t}\n\t\tbreak;\n\n\tcase WE_KEYPRESS:")
# Stage05: native save I/O, handheld placement and access to 256x256 generation.
patch("intro_gui.c","{STR_64, STR_128, INVALID_STRING_ID}","{STR_64, STR_128, STR_256, INVALID_STRING_ID}")
patch("openttd.c","if (_patches.map_x > 7) _patches.map_x = 7;","if (_patches.map_x > 8) _patches.map_x = 8;")
patch("openttd.c","if (_patches.map_y > 7) _patches.map_y = 7;","if (_patches.map_y > 8) _patches.map_y = 8;")
patch("misc_gui.c",'{ extern void trace(const char*); trace("Save/load UI disabled in Stage04"); }\n\treturn;', 'if (mode != SLD_SAVE_GAME && mode != SLD_LOAD_GAME) return;')
patch("misc_gui.c","case SLD_SAVE_GAME:     GenerateFileName(); break;",'case SLD_SAVE_GAME:     strcpy(_edit_str_buf, "SAVE1"); break;')
# Restrict titles to handheld save slots; keep original dialog layout and actions.
patch("misc_gui.c", "w->vscroll.cap = 24;", "w->vscroll.cap = 10;")
# Compact save/load dialog widgets; shrink list and move bottom controls.
f=p/"misc_gui.c"
s=f.read_text(encoding="latin-1")
import re
for name in ("_load_dialog_1_widgets","_save_dialog_widgets"):
    a=s.index("static const Widget "+name+"[]")
    b=s.index("\n};",a)
    block=s[a:b]
    def compact(m):
        y1,y2=map(int,m.groups())
        return ", %5d, %5d,"%(y1-140 if y1>=190 else y1,y2-140 if y2>=190 else y2)
    block=re.sub(r",\s*(\d+),\s*(\d+),\s*(?=STR_|0x0|SPR_)",lambda m: compact(m)+" " if int(m.group(2))>=190 else m.group(0),block)
    s=s[:a]+block+s[b:]
s=s.replace("WDP_CENTER, WDP_CENTER, 257, 294,\n\tWC_SAVELOAD","WDP_CENTER, WDP_CENTER, 257, 154,\n\tWC_SAVELOAD",1)
s=s.replace("WDP_CENTER, WDP_CENTER, 257, 320,\n\tWC_SAVELOAD","WDP_CENTER, WDP_CENTER, 257, 180,\n\tWC_SAVELOAD",1)
s=s.replace("w->resize.height = w->height - 14 * 10;", "w->resize.height = w->height;")
f.write_text(s,encoding="latin-1")
# Only verify reference title hashes on title reads.
patch("saveload.c","return hp_title_read(_sl.fh, _sl.buf, LZO_SIZE);","extern int hp_loading_title;\n\t  return hp_loading_title ? hp_title_read(_sl.fh, _sl.buf, LZO_SIZE) : fread(_sl.buf, 1, LZO_SIZE, _sl.fh);")
patch("saveload.c","assert(len != 0);",'{ if (!len) { extern void trace(const char*); trace("Unexpected save EOF"); _sl.excpt_msg = "Unexpected save EOF"; longjmp(_sl.excpt, 1); } }')
patch("saveload.c","fwrite(_sl.buf, 1, size, _sl.fh);",'if (fwrite(_sl.buf, 1, size, _sl.fh) != size) SlError("file write failed");')
patch("saveload.c","uint version;\n\n\t/* An instance",'''uint version;
    extern int hp_loading_title;
    const char *base = filename + strlen(filename);
    while (base > filename && base[-1] != '/' && base[-1] != '\\\\') --base;
    hp_loading_title = mode == SL_LOAD && strcmp(base, "TITLE.DAT") == 0;

\t/* An instance''')
# Direct streaming avoids save pool allocation and thread machinery.
f=p/"saveload.c";s=f.read_text(encoding="latin-1")
a=s.index('\t\tfmt = GetSavegameFormat("memory"); // write to memory',s.index("SaveOrLoadResult SaveOrLoad"))
b=s.index('\n\t} else { /* LOAD game */',a)
s=s[:a]+'''        fmt = GetSavegameFormat("none");
        _sl.write_bytes = fmt->writer;
        _sl.excpt_uninit = fmt->uninit_write;
        _sl.buf_ori = NULL;
        if (!fmt->init_write()) return AbortSaveLoad();
        _sl_version = SAVEGAME_VERSION;
        hdr[0] = fmt->tag;
        hdr[1] = TO_BE32(SAVEGAME_VERSION << 16);
        if (fwrite(hdr, sizeof(hdr), 1, _sl.fh) != 1) SlError("header write failed");
        BeforeSaveGame();
        SlSaveChunks();
        SlWriteFill();
        fmt->uninit_write();
        if (fclose(_sl.fh) != 0) { _sl.fh = NULL; return SL_ERROR; }
        _sl.fh = NULL;
        { extern void trace(const char*); trace("SAVE PASS"); }
'''+s[b:]
# Refuse non-OTTN files on player load; only known format is supported.
s=s.replace("if (!AfterLoadGame()) return SL_REINIT;",'if (!AfterLoadGame()) return SL_REINIT;\n        if (!hp_loading_title) { extern void trace(const char*); trace("LOAD PASS"); }')
f.write_text(s,encoding="latin-1")
# All oversized dialogs start with visible title; allow panning across entire window.
patch("window.c","w = AllocateWindow(pt.x, pt.y, desc->width, desc->height, desc->proc, desc->cls, desc->widgets);",
'''if (desc->flags & WDF_STD_BTN) {
        if (desc->height > _screen.height - 34) pt.y = FindWindowById(WC_MAIN_TOOLBAR,0) ? 22 : 0;
        if (desc->width > _screen.width) pt.x = 0;
    }
    w = AllocateWindow(pt.x, pt.y, desc->width, desc->height, desc->proc, desc->cls, desc->widgets);''')
f=p/"window.c"
with f.open("a",encoding="latin-1") as out:out.write("""
/* Stylus pan: move the actual window and its viewport, not a bitmap. */
bool hp_pan_target(Window *w, int x, int y)
{
    int widget;
    if (!w || !(w->desc_flags & WDF_STD_BTN) || w->window_class == WC_MAIN_WINDOW ||
        w->window_class == WC_MAIN_TOOLBAR || w->window_class == WC_STATUS_BAR ||
        (w->height <= _screen.height-34 && w->width <= _screen.width)) return false;
    widget = GetWidgetFromPos(w,x-w->left,y-w->top);
    if (widget >= 0 && (w->widget[widget].type == WWT_SCROLLBAR ||
        w->widget[widget].type == WWT_SCROLL2BAR || w->widget[widget].type == WWT_HSCROLLBAR ||
        w->widget[widget].type == WWT_RESIZEBOX)) return false;
    return true;
}
void hp_pan_move(Window *w,int dx,int dy)
{
    int x,y,top=FindWindowById(WC_MAIN_TOOLBAR,0)?22:0;
    int bottom=_screen.height-(FindWindowById(WC_STATUS_BAR,0)?12:0);
    if (!w) return;
    SetWindowDirty(w);
    x=clamp(w->left+dx,min(0,_screen.width-w->width),max(0,_screen.width-w->width));
    y=clamp(w->top+dy,min(top,bottom-w->height),max(top,bottom-w->height));
    if(w->viewport){w->viewport->left+=x-w->left;w->viewport->top+=y-w->top;}
    w->left=x;w->top=y;
    SetWindowDirty(w);
}
bool hp_close_top(void)
{
    Window *w;
    for(w=_last_window;w!=_windows;){
        --w;
        if(w->window_class==WC_SELECT_GAME) continue;
        if(w->desc_flags & WDF_STD_BTN){DeleteWindow(w);return true;}
    }
    return false;
}
""")

patch("saveload.c","if (fmt == endof(_saveload_formats)) {","if (fmt == endof(_saveload_formats)) {\n                if (!hp_loading_title) return AbortSaveLoad();")
# Verify bytes written by the synchronous uncompressed stream after closing.
patch("saveload.c","static void WriteNoComp(uint size)\n{",'''static uint32 hp_save_hash, hp_save_size;
static void HpHashSave(const byte *p,uint n)
{
    while(n--) { hp_save_hash=(hp_save_hash ^ *p++)*16777619u; hp_save_size++; }
}
static bool HpVerifySave(const char *filename)
{
    byte data[512];
    uint n,count=0;
    uint32 hash=2166136261u;
    FILE *f=fopen(filename,"rb");
    if (!f) return false;
    while ((n=fread(data,1,sizeof(data),f))!=0) {
        uint i;
        for(i=0;i<n;i++) hash=(hash^data[i])*16777619u;
        count+=n;
        if(count>hp_save_size){fclose(f);return false;}
    }
    { bool ok=!ferror(f)&&count==hp_save_size&&hash==hp_save_hash;
      extern void record(const char*,unsigned);
      record("Save bytes",count);record("Save checksum",hash);
      fclose(f);return ok; }
}
static void WriteNoComp(uint size)
{
    HpHashSave(_sl.buf,size);''')
patch("saveload.c",'hdr[1] = TO_BE32(SAVEGAME_VERSION << 16);\n        if (fwrite(hdr, sizeof(hdr), 1, _sl.fh) != 1) SlError("header write failed");', '''hdr[1] = TO_BE32(SAVEGAME_VERSION << 16);
        hp_save_hash=2166136261u;hp_save_size=0;
        HpHashSave((const byte*)hdr,sizeof(hdr));
        if (fwrite(hdr, sizeof(hdr), 1, _sl.fh) != 1) SlError("header write failed");''')
patch("saveload.c",'_sl.fh = NULL;\n        { extern void trace(const char*); trace("SAVE PASS"); }','''_sl.fh = NULL;
        if (!HpVerifySave(filename)) { extern void trace(const char*); trace("SAVE VERIFY FAIL"); return SL_ERROR; }
        { extern void trace(const char*); trace("SAVE PASS"); }''')
# Stage06: generation settings before starting a new game; compact two-column dialog.
patch("intro_gui.c","case 2: _switch_mode = SM_NEWGAME; break;","case 2: { extern void ShowNewGameSettings(void); ShowNewGameSettings(); break; }")
patch("settings_gui.c","static GameOptions _opt_mod_temp;","static GameOptions _opt_mod_temp;\nstatic bool hp_generate_after_settings;")
patch("settings_gui.c","case WE_CREATE: /* Setup disabled buttons when creating window */","case WE_CREATE: /* Setup disabled buttons when creating window */\n        if(hp_generate_after_settings) w->widget[10].unkA = STR_0140_NEW_GAME;")
# Put settings in two columns, nine rows; final row of each column is visible.
patch("settings_gui.c","int y, value;","int y, value, x;")
patch("settings_gui.c","for (i = 0; i != GAME_DIFFICULTY_NUM; i++) {\n\t\t\tDrawFrameRect( 5, y,  5 + 8, y + 8, 3,","for (i = 0; i != GAME_DIFFICULTY_NUM; i++) {\n            x=(i/9)*310; y=GAMEDIFF_WND_TOP_OFFSET+(i%9)*(GAMEDIFF_WND_ROWSIZE+2);\n\t\t\tDrawFrameRect(x+5, y, x+5+8, y+8, 3,")
patch("settings_gui.c","DrawFrameRect(15, y, 15 + 8, y + 8, 3,","DrawFrameRect(x+15, y, x+15+8, y+8, 3,")
patch("settings_gui.c","GfxFillRect( 6, y + 1,  6 + 8, y + 8, color);","GfxFillRect(x+6, y+1, x+6+8, y+8, color);")
patch("settings_gui.c","GfxFillRect(16, y + 1, 16 + 8, y + 8, color);","GfxFillRect(x+16, y+1, x+16+8, y+8, color);")
patch("settings_gui.c","DrawStringCentered(10, y, STR_6819, 0);","DrawStringCentered(x+10, y, STR_6819, 0);")
patch("settings_gui.c","DrawStringCentered(20, y, STR_681A, 0);","DrawStringCentered(x+20, y, STR_681A, 0);")
patch("settings_gui.c","DrawString(30, y, STR_6805_MAXIMUM_NO_COMPETITORS + i, 0);","DrawStringTruncated(x+30, y, STR_6805_MAXIMUM_NO_COMPETITORS + i, 0, 277);")
patch("settings_gui.c","x = e->click.pt.x - 5;\n\t\t\tif (!IS_INT_INSIDE(x, 0, 21))","x = e->click.pt.x % 310 - 5;\n\t\t\tif (!IS_INT_INSIDE(x, 0, 21))")
patch("settings_gui.c","btn = y / (GAMEDIFF_WND_ROWSIZE + 2);","if (y/(GAMEDIFF_WND_ROWSIZE+2)>=9) return;\n            btn = y / (GAMEDIFF_WND_ROWSIZE + 2) + (e->click.pt.x / 310)*9;")
patch("settings_gui.c","case 10: { /* Save button - save changes */","case 10: { /* Save button - save changes */\n            if(_game_mode==GM_MENU){\n                bool gen=hp_generate_after_settings;\n                _opt_newgame.diff=_opt_mod_temp.diff;_opt_newgame.diff_level=_opt_mod_temp.diff_level;\n                DeleteWindow(w);InvalidateWindowClasses(WC_SELECT_GAME);\n                if(gen)_switch_mode=SM_NEWGAME;\n                break;\n            }")
# Dispose flag when dialog destroyed; keep original Difficulty menu usable.
patch("settings_gui.c","case WE_MOUSELOOP: /* Handle the visual 'clicking' of the buttons */","case WE_DESTROY: hp_generate_after_settings=false; break;\n\n    case WE_MOUSELOOP: /* Handle the visual 'clicking' of the buttons */")
f=p/"settings_gui.c";s=f.read_text(encoding="latin-1")
a=s.index("static const Widget _game_difficulty_widgets[]");b=s.index("static int32 v_PositionMainToolbar",a)
block=s[a:b].replace("369,","619,").replace("262,","146,").replace("263,   278","147,   164").replace("105,   185,   265,   276","215,   305,   149,   162").replace("186,   266,   265,   276","315,   405,   149,   162").replace("370, 279,","620, 165,")
block=block.replace("void ShowGameDifficulty(void)","static void HpShowDifficulty(bool generate)").replace("memcpy(&_opt_mod_temp, _opt_ptr, sizeof(GameOptions));","hp_generate_after_settings=generate;\n    memcpy(&_opt_mod_temp, _game_mode==GM_MENU ? &_opt_newgame : _opt_ptr, sizeof(GameOptions));")
block += "void ShowGameDifficulty(void){HpShowDifficulty(false);}\nvoid ShowNewGameSettings(void){HpShowDifficulty(true);}\n\n"
s=s[:a]+block+s[b:];f.write_text(s,encoding="latin-1")
# Existing save dialog presents all CF saves, not fixed slots. Disable delete for now.
patch("misc_gui.c","w->vscroll.cap = 10;","w->vscroll.cap = 10;\n    if(mode==SLD_SAVE_GAME) SETBIT(w->disabled_state,11);")
patch("misc_gui.c","case SLD_SAVE_GAME:     strcpy(_edit_str_buf, \"SAVE1\"); break;","case SLD_SAVE_GAME: { unsigned i; char path[260]; for(i=1;i<1000;i++){snprintf(_edit_str_buf,sizeof _edit_str_buf,\"SAVE%u\",i);FiosMakeSavegameName(path,_edit_str_buf,sizeof path);if(!FileExists(path))break;} break; }")
# PC zlib stream reader, no compressor necessary; LZO is already in engine.
patch("saveload.c","static uint ReadNoComp(void)","""extern int hp_inflate_begin(FILE*);
extern int hp_inflate_read(void*,unsigned);
extern int hp_inflate_finish(void);
static bool HpInitZlib(void)
{
    if(!hp_inflate_begin(_sl.fh))return false;
    _sl.bufsize=LZO_SIZE;_sl.buf=_sl.buf_ori=malloc(LZO_SIZE);
    return _sl.buf!=NULL;
}
static uint HpReadZlib(void)
{
    int n=hp_inflate_read(_sl.buf,LZO_SIZE);
    if(n<0)SlError("Invalid zlib stream");
    return (uint)n;
}
static void HpUninitZlib(void){free(_sl.buf_ori);}
static uint ReadNoComp(void)""")
patch("saveload.c",'{\"zlib\",   TO_BE32X(\'OTTZ\'), NULL,         NULL,           NULL,          NULL,           NULL,          NULL}', '{\"zlib\",   TO_BE32X(\'OTTZ\'), HpInitZlib, HpReadZlib, HpUninitZlib, NULL, NULL, NULL}') if False else None
f=p/"saveload.c";s=f.read_text(encoding="latin-1")
s=re.sub(r'{"zlib",\s+TO_BE32X(.*?),\s+NULL,.*?}', lambda m: "{\"zlib\", TO_BE32X('OTTZ'), HpInitZlib, HpReadZlib, HpUninitZlib, NULL, NULL, NULL}", s)
assert 'HpInitZlib, HpReadZlib' in s
s=s.replace("lzo1x_decompress(out + sizeof(uint32)*1, size, _sl.buf, &len, NULL);",'''len=LZO_SIZE;
    if(lzo1x_decompress_safe(out + sizeof(uint32), size, _sl.buf, &len, NULL)!=LZO_E_OK) SlError("Invalid LZO stream");''')
# Check compressed stream checksum and exact payload end before closing.
s=s.replace("SlLoadChunks();\n\t\tfmt->uninit_read();","SlLoadChunks();\n        if(fmt->reader==HpReadZlib && (_sl.bufp!=_sl.bufe || !hp_inflate_finish()))SlError(\"Invalid zlib checksum or trailing data\");\n\t\tfmt->uninit_read();")
s=s.replace("static void NORETURN SlError(const char *msg)","static void NORETURN SlError(const char *msg)")
s += '\nvoid hp_reject_map(void){SlError("Map too large for this HP620LX build");}\n'
f.write_text(s,encoding="latin-1")
patch("misc.c","AllocateMap(_map_dim_x, _map_dim_y);",'''if(_map_dim_x<64||_map_dim_y<64||_map_dim_x>256||_map_dim_y>256||(_map_dim_x&(_map_dim_x-1))||(_map_dim_y&(_map_dim_y-1))){extern void hp_reject_map(void);hp_reject_map();}
    AllocateMap(_map_dim_x, _map_dim_y);''')
patch("minilzo.c","#if 0\n\n#if defined(LZO_TEST_DECOMPRESS_OVERRUN_INPUT)","#if 1\n\n#if defined(LZO_TEST_DECOMPRESS_OVERRUN_INPUT)")
patch("openttd.c","GenerateWorld(GW_NEWGAME, 1<<_patches.map_x, 1<<_patches.map_y);",'''{ extern void record(const char*,unsigned);
       record("Gen terrain",_opt.diff.terrain_type);record("Gen water",_opt.diff.quantity_sea_lakes);
       record("Gen towns",_opt.diff.number_towns);record("Gen industries",_opt.diff.number_industries); }
    GenerateWorld(GW_NEWGAME, 1<<_patches.map_x, 1<<_patches.map_y);''')
patch("saveload.c","if (size >= sizeof(out)) SlError(\"inconsistent size\");","if (size > sizeof(out)-sizeof(uint32)) SlError(\"inconsistent size\");")
patch("saveload.c","_sl.buf = _sl.buf_ori = (byte*)malloc(LZO_SIZE);\n\treturn true;","_sl.buf = _sl.buf_ori = (byte*)malloc(LZO_SIZE);\n\treturn _sl.buf!=NULL;")
# A preflight header failure must not discard the current game. SafeSaveOrLoad already recovers.
patch("openttd.c","if (!SafeSaveOrLoad(_file_to_saveload.name, _file_to_saveload.mode, GM_NORMAL)) {\n\t\t\tLoadIntroGame();","if (!SafeSaveOrLoad(_file_to_saveload.name, _file_to_saveload.mode, GM_NORMAL)) {\n            _opt_ptr=(_game_mode==GM_MENU)?&_opt_newgame:&_opt;")
# Preflight the first MAPS chunk before destroying the running world. SlReadFill
# preserves data for the real parser; the same backend is used for all 3 formats.
patch("saveload.c","uint version;\n    extern int hp_loading_title;","uint version;\n    volatile bool hp_started_load=false;\n    extern int hp_loading_title;")
patch("saveload.c",'ShowInfoF("Load game failed: %s.", _sl.excpt_msg);\n\t\t\treturn SL_REINIT;', 'ShowInfoF("Load game failed: %s.", _sl.excpt_msg);\n\t\t\treturn hp_started_load?SL_REINIT:SL_ERROR;')
patch("saveload.c","InitializeGame(IG_DATE_RESET, 256, 256);\n\n\t\tSlLoadChunks();",'''SlReadFill();
        if(_sl.bufe-_sl.buf>=16 && !memcmp(_sl.buf,"MAPS",4) &&
           _sl.buf[4]==0 && _sl.buf[5]==0 && _sl.buf[6]==0 && _sl.buf[7]==8){
            uint32 x=((uint32)_sl.buf[8]<<24)|((uint32)_sl.buf[9]<<16)|((uint32)_sl.buf[10]<<8)|_sl.buf[11];
            uint32 y=((uint32)_sl.buf[12]<<24)|((uint32)_sl.buf[13]<<16)|((uint32)_sl.buf[14]<<8)|_sl.buf[15];
            if(x<64||y<64||x>256||y>256||(x&(x-1))||(y&(y-1)))SlError("Map too large for HP620LX (64..256)");
        }
        hp_started_load=true;
        InitializeGame(IG_DATE_RESET, 256, 256);

        SlLoadChunks();''')
# Stage07: the platform owns the frame store and main loop.
import re
f=p/'video/null_v.c'
s=f.read_text('latin1')
s=s[:s.index('static void* _null')] + """extern void hp_dirty(int,int,int,int);
static const char* NullVideoStart(const char* const* parm)
{
    _screen.width = _screen.pitch = _cur_resolution[0];
    _screen.height = _cur_resolution[1];
    return NULL;
}
static void NullVideoStop(void) {}
static void NullVideoMainLoop(void) {}
#define NullVideoMakeDirty hp_dirty
""" + s[s.index('static bool NullVideoChangeRes'):]
f.write_text(s,'latin1')
patch('spritecache.c','(512*1024)','(640*1024)')
for name in ['vehicle.c','openttd.c','landscape.c']:
    f=p/name
    s=re.sub(r'(?m)^([ \t]*)hp_(phase|vehicle|tile)\([^;]*?\);',r'\1',f.read_text('latin1'))
    s=s.replace('hp_tile_guard((unsigned)tile,type);','if(type>10) hp_tile_guard((unsigned)tile,type);').replace('hp_tile_guard((unsigned)tile,GetTileType(tile));','if(GetTileType(tile)>10) hp_tile_guard((unsigned)tile,GetTileType(tile));')
    f.write_text(s,'latin1')
patch('gfx.c','memcpy(dst, src, num);','''if ((unsigned)num <= 8) {
                    int j;
                    for (j=0; j<num; ++j) dst[j]=src[j];
                } else memcpy(dst, src, num);''')
# Constant-time owner lookup during sprite compaction. Keep 4-byte alignment.
patch('spritecache.c','uint32 size;\n\tbyte data','uint32 size, owner;\n\tbyte data')
patch('spritecache.c','AllocSprite(size_t);','AllocSprite(size_t, SpriteID);')
patch('spritecache.c','AllocSprite(size_t mem_req)','AllocSprite(size_t mem_req, SpriteID owner)')
patch('spritecache.c','AllocSprite(num);','AllocSprite(num,id);')
patch('spritecache.c','AllocSprite(sizeof(*sprite) + num);','AllocSprite(sizeof(*sprite) + num,id);')
patch('spritecache.c','s->size = mem_req;', 's->size = mem_req; s->owner = owner;')
f=p/'spritecache.c'
s=f.read_text('latin1')
s=s[:s.index('// Locate the sprite')] + '''assert(next->owner < MAX_SPRITES);
            i = &_sprite_ptr[next->owner];
            assert(*i == next->data);
            '''+s[s.index('*i = s->data;'):]
f.write_text(s,'latin1')
# Pathfinding tables: skip unused tail once all live entries are released.
f=p/'queue.c'
s=f.read_text('latin1')
i=s.index('void clear_Hash(')
j=s.index('h->size = 0;',i)
a=s[i:j].replace('uint i;', 'uint i, remaining = h->size;').replace('i<h->num_buckets;', 'remaining && i<h->num_buckets;').replace('h->buckets_in_use[i] = false;', 'h->buckets_in_use[i] = false; --remaining;').replace('free(prev);','free(prev); --remaining;')
f.write_text(s[:i]+a+s[j:],'latin1')
# hpc_openttd Stage08, modified 2026-12-21
patch("strings.c","return _langpack_offs[_langtab_start[string >> 11] + (string & 0x7FF)];",r'''if (string == STR_00CA_ARE_YOU_SURE_YOU_WANT_TO) return "\027Exit to Windows CE?";
    return _langpack_offs[_langtab_start[string >> 11] + (string & 0x7FF)];''')
f=p/'misc_gui.c'
s=f.read_text('latin1')
a=s.index('case SLD_SAVE_GAME: { unsigned i;')
s=s[:a]+'case SLD_SAVE_GAME: GenerateFileName(); break;'+s[s.index('\n',a):]
f.write_text(s,'latin1')
patch('misc_gui.c','GetString(_edit_str_buf, STR_4004);',r'''{
        char raw[512],base[64],path[260],*date=NULL,*q;
        unsigned n=0,i;
        GetString(raw,STR_4004);
        for(q=raw;*q;q++) if(*q==',' && q[1]==' ')date=q;
        if(date){ *date=0; date+=2; } else date="Game";
        for(q=raw;*q && n<36;q++){
            unsigned char c=*q;
            if(!n && (c==' '||c=='.'))continue;
            base[n++]=(c<32||c>=127||strchr("\\/:*?\"<>|",c))?'_':c;
        }
        while(n && (base[n-1]==' '||base[n-1]=='.'))n--;
        base[n]=0;
        if(!n)strcpy(base,"Transport");
        if(strlen(date)>14)date[14]=0;
        for(i=1;i<=999;i++){
            if(i==1)snprintf(_edit_str_buf,sizeof _edit_str_buf,"%s _ %s",base,date);
            else snprintf(_edit_str_buf,sizeof _edit_str_buf,"%s _ %s (%u)",base,date,i);
            FiosMakeSavegameName(path,_edit_str_buf,sizeof path);
            if(path[0] && !FileExists(path))return;
        }
        _edit_str_buf[0]=0;
    }''')
patch('misc_gui.c','_switch_mode = SM_SAVE;\n\t\t\tFiosMakeSavegameName','FiosMakeSavegameName')
patch('misc_gui.c','/* In the editor set up the vehicle engines correctly (date might have changed) */','''if (!_file_to_saveload.name[0]) {
                ShowErrorMessage(INVALID_STRING_ID, STR_4007_GAME_SAVE_FAILED, 0, 0);
                return;
            }
            _switch_mode = SM_SAVE;
            /* In the editor set up the vehicle engines correctly (date might have changed) */''')

# Stage10. Independent of CE headers, with host stubs.
patch('sound.c','if (volume == 0) return;', '''if (volume == 0) return;
#ifndef HP_HOST_TEST
    { extern void hp_effect(unsigned,unsigned); hp_effect(sound, volume); return; }
#endif''')
patch('viewport.c','if (ps2->unk16 & 1) continue;', '''if (ps2->unk16 & 1) continue;
                /* Neither the overlap test nor the original swap rule can
                   succeed beyond the far edge. Check both endpoints. */
                if ((ps2->tile_x > ps->tile_right && ps2->tile_right >= ps->tile_right) ||
                    (ps2->tile_y > ps->tile_bottom && ps2->tile_bottom >= ps->tile_bottom)) continue;''')
patch('tree_cmd.c','#include "variables.h"','#include "variables.h"\n#include "gfx.h"')
patch('tree_cmd.c','\tStartSpriteCombine();','''    /* Low detail at maximum zoom keeps a single representative tree. */
    if (_cur_dpi->zoom == 2 && !(_display_opt & DO_FULL_DETAIL)) {
        if (!(_display_opt & DO_TRANS_BUILDINGS) || !_patches.invisible_trees) {
            uint32 image = s[0] + ((ti->map5 >> 6) ? 3 : GB(ti->map5,0,3));
            if (_display_opt & DO_TRANS_BUILDINGS) MAKE_TRANSPARENT(image);
            AddSortableSpriteToDraw(image,ti->x+d->x,ti->y+d->y,5,5,0x10,z);
        }
        return;
    }
    StartSpriteCombine();''')
patch('saveload.c','hp_loading_title = mode == SL_LOAD && strcmp(base, "TITLE.DAT") == 0;', '''hp_loading_title = mode == SL_LOAD && strcmp(base, "TITLE.DAT") == 0;
    extern void hp_status(const char*,unsigned);
    if (!hp_loading_title) hp_status(mode == SL_SAVE ? "SAVING GAME" : "LOADING GAME",1);''')
for needle,label,num in [('BeforeSaveGame();','WRITING GAME',3),('if (!HpVerifySave(filename))','VERIFYING SAVE',5),('SlLoadChunks();','READING WORLD',3),('if (!AfterLoadGame()) return SL_REINIT;','RESTORING GAME',5)]:
    patch('saveload.c',needle,'if (!hp_loading_title) hp_status("%s",%d);\n        '%(label,num)+needle)
patch('misc.c','void GenerateWorld(int mode, uint size_x, uint size_y)\n{','void GenerateWorld(int mode, uint size_x, uint size_y)\n{\n    extern void hp_status(const char*,unsigned);')
for name,label,num in [('GenerateLandscape','TERRAIN',2),('GenerateTowns','TOWNS',3),('GenerateTrees','TREES',4),('GenerateIndustries','INDUSTRIES',5)]:
    patch('misc.c','\t'+name+'();','\thp_status("'+label+'",'+str(num)+'); '+name+'();')
patch('misc.c','for(i=0x500; i!=0; i--)','hp_status("FINALIZING WORLD",6);\n        for(i=0x500; i!=0; i--)')

# Pocket PC P02: preserve engine widget indices, replace coordinates only.
def layout(file,name,rects,extra=''):
    s=(p/file).read_text('latin1')
    a=s.index('static const Widget '+name+'[]')
    b=s.index('WIDGETS_END',a)
    old=s[a:s.rindex('{',a,b)]
    lines=old.splitlines(True)
    n=0
    for j,l in enumerate(lines):
        if 'WWT_' not in l:continue
        parts=l.split(',')
        if n in rects:
            parts[3:7]=map(str,rects[n])
            lines[j]=','.join(parts)
        n+=1
    patch(file,old,''.join(lines)+extra)

intro='intro_gui.c'
rect={0:(0,315,0,13),1:(0,315,14,207),2:(5,156,18,40),3:(159,310,18,40),
      10:(137,183,104,122),11:(184,204,104,122),12:(222,268,104,122),13:(269,289,104,122)}
for i in range(4):rect[6+i]=(2+78*i,78+78*i,45,99)
for i in range(6):
    x=5+(i%2)*154;y=128+26*(i//2)
    rect[14+i]=(x,x+151,y,y+22)
rect[14]=(5,104,128,150)
rect[15]=(211,310,128,150)
layout(intro,'_select_game_widgets',rect,'{ WWT_PANEL, RESIZE_NONE, 12, 107,208,128,150,0,STR_NULL},\n')
patch(intro,'336, 197','316, 208')
patch(intro,'DrawWindowWidgets(w);\n\n\t\tDrawStringRightAligned(216, 121','''w->hidden_state=(1U<<4)|(1U<<5);
        w->widget[14].unkA=STR_NULL; w->widget[15].unkA=STR_NULL;
        w->click_state &= ~(1U<<14);
        DrawWindowWidgets(w);
        DoDrawStringCentered(54,134,"Sound",16);
        {extern int pocket_light;DoDrawStringCentered(157,134,pocket_light==0?"Original":pocket_light==1?"Bright":"Extra bright",16);}
        DoDrawStringCentered(260,134,"Mark log",16);
        DrawStringRightAligned(128, 108''')
for a,b in [(223,149),(270,211),(283,234)]:patch(intro,str(a)+', 121',str(b)+', 108')
patch(intro,'case 15:\n#ifdef ENABLE_NETWORK','''case 14: ShowMusicWindow();break;
        case 15: {extern void pocket_command(unsigned);pocket_command(16384);break;}
        case 20: {extern void pocket_brightness(void);pocket_brightness();SetWindowDirty(w);break;}
        case 100:
#ifdef ENABLE_NETWORK''')
settings='settings_gui.c'
rect={1:(11,311,0,13),2:(0,311,14,39),7:(3,308,40,58),8:(0,311,59,194),9:(0,311,195,221),10:(4,153,198,218),11:(158,307,198,218)}
for i in range(4):rect[i+3]=(3+77*i,78+77*i,17,36)
layout(settings,'_game_difficulty_widgets',rect)
for a,b in [('620, 165','312, 222'),('static bool hp_generate_after_settings;','static int pocket_page; static bool hp_generate_after_settings;'),('hp_generate_after_settings=generate;', 'hp_generate_after_settings=generate; pocket_page=0;'),('GAMEDIFF_WND_TOP_OFFSET = 45','GAMEDIFF_WND_TOP_OFFSET = 63'),('GAMEDIFF_WND_ROWSIZE    = 9','GAMEDIFF_WND_ROWSIZE    = 13'),('STR_6838_SHOW_HI_SCORE_CHART,STR_NULL','STR_NULL,STR_NULL'),('click_a = _difficulty_click_a;', '''DoDrawStringCentered(156,44,pocket_page?"<<   2 / 2    World and economy":"1 / 2    Competition and costs   >>",16);
        click_a = _difficulty_click_a;'''),('x=(i/9)*310;', '''if(i/9!=pocket_page){click_a>>=1;click_b>>=1;disabled>>=1;continue;}
            x=0;'''),('x+5+8, y+8','x+5+13, y+11'),('x+15, y, x+15+8, y+8','x+20, y, x+33, y+11'),('x+10, y, STR_6819','x+12, y+1, STR_6819'),('x+20, y, STR_681A','x+27, y+1, STR_681A'),('x+30, y, STR_6805','x+39, y+1, STR_6805'),(' + i, 0, 277',' + i, 0, 270'),('e->click.pt.x % 310 - 5','e->click.pt.x - 5'),('IS_INT_INSIDE(x, 0, 21)','IS_INT_INSIDE(x, 0, 29)'),('(e->click.pt.x / 310)*9','pocket_page*9'),('GAMEDIFF_WND_ROWSIZE + 2) >= 9','GAMEDIFF_WND_ROWSIZE + 2) >= 12'),('if (x >= 10) {\n\t\t\t\t// Increase button','if (x >= 15) {\n\t\t\t\t// Increase button'),('ShowHighscoreTable(_opt_mod_temp.diff_level, -1);','pocket_page^=1;SetWindowDirty(w);')]:
    patch(settings,a,b)
main='main_gui.c'
layout(main,'_toolb_normal_widgets',{},'''{ WWT_PANEL, RESIZE_NONE, 14, 0,27,0,21,0,STR_NULL},
{ WWT_PANEL, RESIZE_NONE, 14, 292,319,0,21,0,STR_NULL},
{ WWT_PANEL, RESIZE_NONE, 14, 0,21,0,21,0,STR_NULL},
''')
patch(main,'static void MainToolbarWndProc(Window *w, WindowEvent *e)\n{\n\tswitch(e->event) {','''
static unsigned pocket_bar;
static void PocketLayout(Window *w){
    static const byte pages[3][12]={
        {0,3,17,18,19,20,21,22,23,4,1,2},
        {0,3,17,18,13,14,15,16,7,5,6,12},
        {0,3,17,18,8,9,10,11,24,25,26,29}
    };
    w->hidden_state=((1U<<27)-1)|(1U<<29);
    for(int i=0;i<12;i++){
        int k=pages[pocket_bar][i]; w->hidden_state&=~(1U<<k);
        w->widget[k].left=28+22*i; w->widget[k].right=49+22*i;
    }
}
void pocket_turn(int d){
    Window *w=FindWindowById(WC_MAIN_TOOLBAR,0);
    if(!w||_game_mode!=GM_NORMAL||_popup_menu_active)return;
    pocket_bar=(pocket_bar+3+d)%3;PocketLayout(w);SetWindowDirty(w);
}
static void MainToolbarWndProc(Window *w, WindowEvent *e)
{
    switch(e->event) {
    case WE_CREATE: pocket_bar=0;PocketLayout(w);break;''')
patch(main,'''DrawWindowWidgets(w);
		break;
	}

	case WE_CLICK: {
		if (_game_mode != GM_MENU && !HASBIT(w->disabled_state, e->click.widget))''','''DrawWindowWidgets(w);
        for(int i=0;i<6;i++){
            GfxFillRect(8+i,8-i,8+i,8+i,16);
            GfxFillRect(311-i,8-i,311-i,8+i,16);
        }
        for(int i=0;i<3;i++)for(int side=0;side<2;side++){
            int x=6+6*i+292*side;GfxFillRect(x,16,x+3,18,i==pocket_bar?15:131);
        }
        if(pocket_bar==2)DoDrawStringCentered(281,6,"Log",16);
        break;
    }
    case WE_CLICK: {
        int k=e->click.widget;
        if(k==27||k==28){pocket_turn(k==27?-1:1);break;}
        if(k==29){extern void pocket_command(unsigned);pocket_command(16384);break;}
        if(k==24){ShowMusicWindow();break;}
        if(k>=0 && k<27 && _game_mode != GM_MENU && !HASBIT(w->disabled_state, e->click.widget))''')
patch(main,'0, 0, 640, 22,\n\tWC_MAIN_TOOLBAR,0,\n\tWDF_STD_TOOLTIPS | WDF_DEF_WIDGET,\n\t_toolb_normal_widgets','0, 0, 320, 22,\n\tWC_MAIN_TOOLBAR,0,\n\tWDF_STD_TOOLTIPS | WDF_DEF_WIDGET,\n\t_toolb_normal_widgets')
for width,cast in [(160,'(byte)main_button'),(241,'main_button')]:
    patch(main,'x += w->left;\n\n\tSETBIT(w->click_state, '+cast+');','x = clamp(w->left + w->widget[(byte)main_button].left,0,320-'+str(width)+');\n\n\tSETBIT(w->click_state, '+cast+');')
layout(main,'_main_status_widgets',{0:(0,89,0,11),1:(90,199,0,11),2:(221,319,0,11)},'{ WWT_PANEL, RESIZE_NONE, 14,200,220,0,11,0,STR_NULL},\n')
f=p/main
s=f.read_text('latin1').replace('640, 12,','320, 12,').replace('141, 1, 358, 11','91, 1, 108, 11').replace('70, 1, (_pause || _patches.status_long_date) ? STR_00AF : STR_00AE','45, 1, STR_00AE').replace('Centered(570, 1','CenteredTruncated(222,318, 1').replace('Centered(320, 1','CenteredTruncated(92,198, 1').replace('489, 2','189, 2')
f.write_text(s,'latin1')
patch('window.c','w = AllocateWindow(pt.x, pt.y, desc->width','if(desc->width<=320)pt.x=clamp(pt.x,0,320-desc->width);\n    w = AllocateWindow(pt.x, pt.y, desc->width')
rail={1:(11,229,0,13),2:(230,241,0,13),3:(0,241,36,57)}
for i in range(8):rail[4+i]=(22*i,22*i+21,14,35)
rail[3]=(176,241,14,35)
x=0
for i,width in enumerate([42,22,42,22,22,22,22],12):
    rail[i]=(x,x+width-1,36,57);x+=width
rail[3]=(194,241,36,57)
layout('rail_gui.c','_build_rail_widgets',rail)
patch('rail_gui.c','640-372, 22, 372, 36','0, 22, 242, 58')
patch(intro,'w->widget[14].unkA=STR_NULL;', 'w->widget[14].type=w->widget[15].type=WWT_PANEL;w->widget[14].unkA=STR_NULL;')
patch(settings,'WWT_TEXTBTN,   RESIZE_NONE,    10,3,308,40,58, STR_NULL','WWT_PANEL,   RESIZE_NONE,    10,3,308,40,58, STR_NULL')
patch('gfx.c','\tw = _cursor.size.x;','\tif (_cursor.sprite == SPR_CURSOR_MOUSE) return;\n\tw = _cursor.size.x;')
patch('lang/english.txt',"City council's attitude towards area restructuring:",'City council attitude:')
patch('news_gui.c','WP(w, def_d).data_1 = 360;', 'WP(w, def_d).data_1 = 129;')
patch('window.c','if (desc->height > _screen.height - 34) pt.y = FindWindowById(WC_MAIN_TOOLBAR,0) ? 22 : 0;', 'if (desc->height > _screen.height - 34) pt.y = FindWindowById(WC_MAIN_TOOLBAR,0) ? 22 : max(0,(_screen.height-desc->height)/2);')

# Pocket PC controls are drawn in logical landscape coordinates.
patch(main,'SetDParam(0, _date);\n\t\tDrawStringCentered(\n','''{
            extern int pocket_light;
            int c=pocket_light==0?16:pocket_light==1?15:184;
            GfxFillRect(208,4,212,7,c);
            GfxFillRect(209,3,211,8,c);
            GfxFillRect(205,5,206,6,c);GfxFillRect(214,5,215,6,c);
            GfxFillRect(210,1,210,1,c);GfxFillRect(210,10,210,10,c);
            for(int i=-1;i<=1;i+=2){
                GfxFillRect(210+i*4,2,210+i*4,2,c);
                GfxFillRect(210+i*4,9,210+i*4,9,c);
            }
        }
        SetDParam(0, _date);
        DrawStringCentered(''')
patch(main,'case 1: ShowLastNewsMessage(); break;\n\t\t\tcase 2:', '''case 3: {extern void pocket_brightness(void);pocket_brightness();SetWindowDirty(w);break;}
            case 1: ShowLastNewsMessage(); break;
            case 2:''')
patch('music_gui.c','MusicVolumeChanged(new_vol);','''MusicVolumeChanged(new_vol);
#ifndef HP_HOST_TEST
                else {extern void hp_sound_volume(unsigned);hp_sound_volume(new_vol);}
#endif''')
patch('music_gui.c','w->click_state |= 0x280;', '''w->click_state |= 0x280;
        w->disabled_state |= 0x3fc3c;''')
patch('sound.c','hp_effect(sound, volume); return; }\n#endif','hp_effect(sound, volume); return; }\n#else\n    return;\n#endif')
misc='misc_gui.c'
patch(misc,'190, 219, 260, 42,','WDP_CENTER, WDP_CENTER, 260, 42,')
patch(misc,'void DrawEditBox(Window *w, querystr_d *string, int wid)\n{','''extern int pocket_sip_left;
extern void pocket_keyboard(void);
void DrawEditBox(Window *w, querystr_d *string, int wid)
{
    if(w->window_class==WC_QUERY_STRING || w->window_class==WC_SAVELOAD){
        const Widget *box=w->widget+wid;
        const Textbuf *t=&string->text;
        int x=max(box->left+2,pocket_sip_left-w->left+3);
        int right=box->right-36;
        int width=right-x;
        DrawPixelInfo clip,*prev=_cur_dpi;
        GfxFillRect(box->left+1,box->top+1,box->right-1,box->bottom-1,215);
        DrawFrameRect(right+1,box->top-1,box->right,box->bottom+1,12,pocket_sip_left?FR_LOWERED:0);
        DoDrawStringCentered(right+18,box->top+1,pocket_sip_left?"Hide":"KB",16);
        if(width>8 && FillDrawPixelInfo(&clip,NULL,x,box->top+1,width,11)){
            int dx=min(0,width-8-(int)t->caretxoffs);
            _cur_dpi=&clip;
            DoDrawString(t->buf,dx,0,8);
            if(t->caret)DoDrawString("_",dx+t->caretxoffs,0,12);
            _cur_dpi=prev;
        }
        return;
    }''')
patch(misc,'case 3: DeleteWindow(w); break;\n\t\tcase 4:\npress_ok:', '''case 5: pocket_keyboard();SetWindowDirty(w);break;
        case 3: DeleteWindow(w); break;
        case 4:
press_ok:''')
patch(misc,'case 2: /* Sort save names by name */','''case 10:
            if(_saveload_mode==SLD_SAVE_GAME){pocket_keyboard();SetWindowDirty(w);}
            break;
        case 2: /* Sort save names by name */''')
