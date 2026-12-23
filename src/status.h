/* 5x7 column glyphs. Draw via existing GDI DIB even before game fonts load. */
static const u8 caps[26][5]={
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {65,65,127,65,65},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
 {3,4,120,4,3},{97,81,73,69,67}
};
static void banner(const char *s,unsigned step){
    unsigned n=0;while(n<25&&s[n])n++;
    for(unsigned y=0;y<48;y++){
        u8 *line=pixels+(239-96-y)*640+160;
        for(unsigned x=0;x<320;x++){
            u8 c=(x<2||x>=318||y<2||y>=46)?255:1;
            if(step&&y>=33&&y<39&&x>=16&&x<304)
                c=x<16+step*48?31:73;
            line[x]=c;
        }
    }
    for(unsigned i=0;i<n;i++){
        if(s[i]<'A'||s[i]>'Z')continue;
        unsigned x=320-6*n+i*12;
        for(unsigned col=0;col<5;col++)for(unsigned y=0;y<14;y++)
            if(caps[s[i]-'A'][col]&(1u<<(y>>1))){
                u8 *d=pixels+(239-96-(step?10:17)-y)*640+x+col*2;
                d[0]=d[1]=255;
            }
    }
    BitBlt(screen,160,96,320,48,memdc,160,96,0xcc0020);
}
void hp_status(const char *msg,unsigned step){
    if(!pixels||!win||GetForegroundWindow()!=win)return;
    notice=0;banner(msg,step);hp_dirty(160,96,320,48);
}
