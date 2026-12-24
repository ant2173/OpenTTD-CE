/* Append at stage boundaries. Close the handle so a reset leaves a readable prefix. */
extern H GetModuleHandleW(const W*),GetProcAddressW(H,const W*);
extern D GetLastError(void),SetFilePointer(H,long,long*,D);
static char logtext[4096],logname[]="logs/ARM0000.LOG";
static W wide[320],logpath[260];
static D started,last_write;
static unsigned pos,ready;
static void show(const char*s){unsigned i=0;while(s[i]&&i<319){wide[i]=(unsigned char)s[i];i++;}wide[i]=0;MessageBoxW(0,wide,WS("OpenTTD CE ARM 0.3.0 alpha1"),0);}
static void flush_log(void){
 if(!ready||!pos)return;
 H h=CreateFileW(logpath,0x40000000,1,0,3,0x80,0);
 D n=0;
 if(!h||h==(H)-1){ready=0;return;}
 if(SetFilePointer(h,0,0,2)==0xffffffffu||!WriteFile(h,logtext,pos,&n,0)||n!=pos)ready=0;
 CloseHandle(h);pos=0;last_write=GetTickCount();
}
static void append(const char*s){
 if(!ready)return;
 while(*s){if(pos>=sizeof logtext-1)flush_log();if(!ready)return;logtext[pos++]=*s++;}
}
void trace(const char*s){
 char b[40];snprintf(b,sizeof b,"[%u ms] ",(unsigned)(GetTickCount()-started));
 append(b);append(s);append("\r\n");
 if(pos>3000||GetTickCount()-last_write>=2000)flush_log();
}
void record(const char*s,unsigned v){char b[140];snprintf(b,sizeof b,"%s: %u",s,v);trace(b);}
void checkpoint(const char*s){trace(s);flush_log();}
static void (*memstat)(D*);
void log_memory(void){
 if(memstat){D m[8]={32};memstat(m);record("RAM free KiB",m[3]>>10);record("RAM total KiB",m[2]>>10);}
 record("Game heap peak",heap_peak());
}
int log_mark(void){checkpoint("USER REPORT");log_memory();flush_log();return ready;}
const char *log_file(void){return logname+5;}
static void startlog(void){
 started=last_write=GetTickCount();
 W dir[260];hp_wide("logs",dir);CreateDirectoryW(dir,0);
 for(int i=0;i<10000;i++){
  int n=i;
  for(int k=11;k>=8;k--){logname[k]='0'+n%10;n/=10;}
  if(!hp_wide(logname,logpath))break;
  H h=CreateFileW(logpath,0x40000000,1,0,1,0x80,0);
  if(h&&h!=(H)-1){ready=1;CloseHandle(h);break;}
  D e=GetLastError();if(e!=80&&e!=183)break;
 }
 if(!ready){show("Cannot create logs/ARMxxxx.LOG. Use a writable folder. Continuing without a log.");return;}
 checkpoint("OpenTTD CE 0.3.0-alpha1 ARMv4 / build A02");
 H core=GetModuleHandleW(WS("coredll.dll"));
 int (*version)(D*)=GetProcAddressW(core,WS("GetVersionExW"));
 void (*sys)(D*)=GetProcAddressW(core,WS("GetSystemInfo"));
 void (*local)(W*)=GetProcAddressW(core,WS("GetLocalTime"));
 memstat=GetProcAddressW(core,WS("GlobalMemoryStatus"));
 if(local){W t[8]={0};char b[70];local(t);snprintf(b,sizeof b,"Local %04u-%02u-%02u %02u:%02u:%02u",t[0],t[1],t[3],t[4],t[5],t[6]);trace(b);}
 if(version){D v[69]={276};if(version(v)){record("CE major",v[1]);record("CE minor",v[2]);record("CE build",v[3]);}}
 if(sys){D s[16]={0};sys(s);record("CPU architecture",s[0]&65535);record("Processor type",s[6]);record("Processor level",s[8]&65535);}
 log_memory();flush_log();
}
