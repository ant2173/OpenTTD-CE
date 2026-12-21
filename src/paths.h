/* hpc_openttd: keep the install path in UTF-16. The engine only sees
   relative paths, including on cards with non-ASCII volume names. */
static unsigned short appdir[260];
static unsigned appchars;
static int set_directory(unsigned count){
    if(!count||count>=260||appdir[0]!='\\')return 0;
    while(count&&appdir[count-1]!='\\')count--;
    if(!count||count>187)return 0;
    appdir[count]=0;appchars=count;return 1;
}
int hp_wide(const char*name,unsigned short*out){
    if(!appchars||!name||!*name)return 0;
    if(name[0]=='.' && name[1]=='/')name+=2;
    unsigned n=0;
    for(;n<appchars;n++)out[n]=appdir[n];
    for(;*name;name++){
        unsigned c=(unsigned char)*name;
        if(n>=259||c>=128||c==':')return 0;
        if(c=='/'||c=='\\'){
            if(out[n-1]=='\\')continue;
            c='\\';
        }
        out[n++]=c;
    }
    out[n]=0;return 1;
}
