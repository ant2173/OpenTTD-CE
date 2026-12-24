static W strip[48][320] __attribute__((aligned(4)));
static void stripe(int x,int y,unsigned c){
 unsigned pos=(y-(hp_h/2-24))*320+x-(hp_w/2-160);
 if(rgb16||direct)((W*)strip)[pos]=c==255?65535:c==1?0x10a6:c==31?0x27f8:0x4a2a;
 else ((u8*)strip)[pos]=c;
}
static void draw_banner(const char*s,unsigned step,void*gxbuf){
 int n=0;while(n<25&&s[n])n++;
 int x0=hp_w/2-160,y0=hp_h/2-24;
 for(int y=0;y<48;y++)for(int x=0;x<320;x++){
  unsigned c=x<2||x>=318||y<2||y>=46?255:1;
  if(step&&y>=33&&y<39&&x>=16&&x<304)c=x<16+step*48?31:73;
  stripe(x+x0,y+y0,c);
 }
 for(int i=0;i<n;i++)for(int col=0;col<5;col++)for(int j=0;j<14;j++){
  int idx=s[i]>='A'&&s[i]<='Z'?s[i]-'A':s[i]>='0'&&s[i]<='9'?26+s[i]-'0':-1;
  static const u8 digits[10][5]={{62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},{24,20,18,127,16},{47,73,73,73,49},{62,73,73,73,50},{1,113,9,5,3},{54,73,73,73,54},{38,73,73,73,62}};
  if(idx<0||!((idx<26?caps[idx][col]:digits[idx-26][col])&(1u<<(j>>1))))continue;
  int x=hp_w/2-6*n+i*12+col*2,y=y0+(step?10:17)+j;
  stripe(x,y,255);stripe(x+1,y,255);
 }
 unsigned bytes=(rgb16||gxbuf)?2:1;
 for(unsigned j=0;j<48;j++){
  u8*dest=gxbuf?(u8*)gxbuf:pixels;
  unsigned y=gxbuf?y0+j:hp_h-1-y0-j;
  for(int x=0;x<320;x++){
   int at=x*240+y0+j;
   if(bytes==2)((W*)dest)[at]=strip[j][x];else dest[at]=((u8*)strip)[j*320+x];
  }
 }
}
static void blit_banner(void){
 int x0=hp_w/2-160,y0=hp_h/2-24;
 if(!BitBlt(screen,y0,0,48,320,memdc,y0,0,0xcc0020)){failures++;repaint=1;}
}
void hp_status(const char *msg,unsigned step){
 pause_metrics();checkpoint(msg);
 if(!pixels||!win||GetForegroundWindow()!=win)return;
 notice=0;overlay_dirty=0;hp_dirty(hp_w/2-160,hp_h/2-24,320,48);
 if(direct){
  H d=origin()?begin():0;
  if(d&&!((D)d&3)){draw_banner(msg,step,d);if(end())return;}
  else if(d)end();
  failures++;stopgx();trace("GAPI failed, using GDI");
 }
 draw_banner(msg,step,0);blit_banner();
}
