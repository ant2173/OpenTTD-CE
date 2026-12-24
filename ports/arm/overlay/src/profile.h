/* Active-interval counters. A driver change, a status screen or a loss
   of focus closes the interval before the blocking operation. */
#include <string.h>
#include <stdio.h>
enum { CADENCE, LOGIC, PAINT, CONVERT, TRANSFER, PRESENT, GX_BEGIN, GX_END, MOVING, METRICS };
typedef struct {unsigned bins[256],sum,high,n;} Timing;
static struct {
 Timing time[METRICS];
 unsigned loops,ticks,displayed,empty,tiles,area,calls,scroll,previous,previousShown;
 Timing actual;
} perf;
static unsigned reset_clock=1,skip_sample,scrolling;
static void sample(Timing *m,unsigned ms){
 m->bins[ms<255?ms:255]++;m->sum+=ms;m->n++;if(ms>m->high)m->high=ms;
}
static void hist(const char*name,const Timing*m){
 if(!m->n)return;
 unsigned a=(m->n*50+99)/100,b=(m->n*95+99)/100,c=(m->n*99+99)/100;
 unsigned p=0,q=0,r=0,sum=0;
 for(unsigned i=0;i<256;i++){
  sum+=m->bins[i];
  if(sum<a)p=i+1;if(sum<b)q=i+1;if(sum<c)r=i+1;
 }
 char line[150];snprintf(line,sizeof line,"%s n=%u total=%u P50=%u P95=%u P99=%u max=%u",name,m->n,m->sum,p,q,r,m->high);trace(line);
}
static void stats(void){
 extern void hp_audio_stats(void);
 if(perf.loops){
  static const char*const labels[]={"Loop gap","Logic","Paint","Convert","Driver","Present","GX begin","GX end","Scroll present"};
  trace(direct?"INTERVAL GAPI ms":"INTERVAL GDI ms");
  record("Loop frames",perf.loops);record("Game ticks",perf.ticks);record("Scrolling loops",perf.scroll);
  record("Shown frames",perf.displayed);record("Unchanged frames",perf.empty);
  record("Converted tiles",perf.tiles);record("BitBlt calls",perf.calls);record("Blit tiles",perf.area);
  for(int i=0;i<METRICS;i++)hist(labels[i],&perf.time[i]);
  hist("Shown gap",&perf.actual);
  memset(&perf,0,sizeof perf);
 }
 record("Total GDI frames",gdi_frames);record("Total GAPI frames",fast_frames);
 record("Presentation failures",failures);record("Arrow events",arrows);
 hp_audio_stats();
}
static void pause_metrics(void){
 if(perf.loops)stats();
 reset_clock=skip_sample=1;
}
int hp_resume_clock(void){
 int v=reset_clock;reset_clock=0;skip_sample=0;return v;
}
void hp_phase_times(unsigned logic,unsigned paint,unsigned ticks,int scroll){
 if(skip_sample)return;
 scrolling=scroll;perf.ticks+=ticks;
 sample(&perf.time[LOGIC],logic);sample(&perf.time[PAINT],paint);
}
static void measured(unsigned start,unsigned convert,unsigned driver,unsigned lock,int shown){
 if(skip_sample)return;
 unsigned now=clock_ms();
 if(perf.previous)sample(&perf.time[CADENCE],now-perf.previous);
 perf.previous=now;
 perf.loops++;perf.scroll+=scrolling;perf.tiles+=converted;
 if(shown){
  perf.displayed++;
  if(perf.previousShown)sample(&perf.actual,now-perf.previousShown);
  perf.previousShown=now;
  if(direct){sample(&perf.time[GX_BEGIN],lock);sample(&perf.time[GX_END],driver-lock);}
  sample(&perf.time[TRANSFER],driver);
  sample(&perf.time[PRESENT],now-start);
  if(scrolling)sample(&perf.time[MOVING],now-start);
 }else perf.empty++;
 sample(&perf.time[CONVERT],convert);
 if(perf.time[CADENCE].sum>=60000){pause_metrics();log_memory();report();}
}
