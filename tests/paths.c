#include <assert.h>
#include <stdio.h>
#include <uchar.h>
#include <string.h>
#include "../src/paths.h"
static void check(const char16_t*exe,const char*relative,const char16_t*expected){
    unsigned i=0;unsigned short out[260];
    do{appdir[i]=exe[i];}while(exe[i++]);
    assert(set_directory(i-1));
    assert(hp_wide(relative,out));
    for(unsigned j=0;;j++){assert(out[j]==expected[j]);if(!out[j])break;}
}
int main(void){
    check(u"\\Storage Card\\Program Files\\hpc_ttd\\hpc_openttd.exe","./savegame/New Frenhill Transport _ 1st Jan 1950.SAV",u"\\Storage Card\\Program Files\\hpc_ttd\\savegame\\New Frenhill Transport _ 1st Jan 1950.SAV");
    check(u"\\Карта памяти\\Игры\\hpc_openttd.exe","./ENGLISH.LNG",u"\\Карта памяти\\Игры\\ENGLISH.LNG");
    check(u"\\hpc_openttd.exe","./savegame/*",u"\\savegame\\*");
    check(u"\\Storage Card\\hpc_openttd.exe","./savegame\\autosave0.sav",u"\\Storage Card\\savegame\\autosave0.sav");
    assert(!set_directory(260));
    puts("Installation paths PASS");
}
