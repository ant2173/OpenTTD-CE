#include HEADER
int hp_w=640,hp_h=240;
unsigned result[5];
void run(unsigned *d, unsigned char*s,int mode){
 for(int i=0;i<60;i++)pending[i]=((unsigned*)s)[i];
 convert_tiles(mode,s+1008,s+240,(void*)d,0);
 result[0]=left_tile;result[1]=right_tile;result[2]=top_tile;result[3]=bottom_tile;
#ifdef NEW
 result[4]=area;
#endif
}
