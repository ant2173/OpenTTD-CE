#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build/check
rm -f build/check/*.o
for f in malloc realloc free calloc memset memcpy memmove memcmp; do
    flags+=(-D$f=hp_$f)
    rename+=(--redefine-sym "$f=hp_$f")
done
echo '#include <string.h>
#include <stdlib.h>
char* hp_strdup(const char*s){size_t n=strlen(s)+1;char*p=malloc(n);if(p)memcpy(p,s,n);return p;}' | gcc -x c -O2 "${flags[@]}" -c -o build/check/dup.o -
rename+=(--redefine-sym strdup=hp_strdup)
for f in heap memory; do
    gcc -O2 -ffreestanding -fno-strict-aliasing -DHEAP_BYTES=3145728 "${flags[@]}" -c src/$f.c -o build/check/$f.o
done
for f in build/host/*.o; do objcopy "${rename[@]}" "$f" "build/check/${f##*/}"; done
gcc -Wl,--gc-sections -o build/check/sim build/check/*.o
HP_LONG=1 build/check/sim
HP_GENERATE=1 HP_SCROLL=1 HP_ROUNDTRIP=1 build/check/sim
HP_WORLD=7 HP_PAN=1 HP_ROUNDTRIP=1 build/check/sim
HP_WORLD=8 HP_SCROLL=1 HP_ROUNDTRIP=1 build/check/sim
HP_WORLD=6 HP_NAMED=1 build/check/sim
HP_WORLD=6 HP_GUI=1 build/check/sim
