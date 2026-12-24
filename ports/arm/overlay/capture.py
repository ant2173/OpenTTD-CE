from pathlib import Path
p=Path('src/host_main.c')
s=p.read_text().replace('    present_tiles(src','''    if(getenv("CAPTURE")){
        static FILE*cap;
        if(!cap)cap=fopen(getenv("CAPTURE"),"wb");
        fwrite(pending,4,60,cap);fwrite(pal,1,768,cap);fwrite(src,1,hp_w*hp_h,cap);
    }
    present_tiles(src''')
s=s.replace('host_frames>=33','host_frames>=96').replace('host_frames>=16&&host_frames<30','host_frames>=48&&host_frames<80').replace('host_frames<22','host_frames<64')
Path('build/capture.c').write_text(s)
