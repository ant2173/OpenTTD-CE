#!/bin/bash
set -eu
Z=${ZIG:-zig}
FLAGS=(-target arm-freestanding-eabi -mcpu=strongarm1100 -marm -O2 -std=gnu99 -fgnu89-inline -fcommon -ffreestanding -fno-builtin -fno-strict-aliasing -fshort-wchar -ffunction-sections -fdata-sections -DLZO_NO_SYS_TYPES_H -include ctype.h -Iinclude -Iengine)
for f in headless title_io render platform_common ce_main ce_video ce_audio heap memory stdio_ce libc_more inflate_small; do
 "$Z" cc "${FLAGS[@]}" -DHEAP_BYTES=3145728 -c src/$f.c -o build/$f.o
done
"$Z" cc -target arm-freestanding-eabi -mcpu=strongarm1100 -marm -c src/tiles.S -o build/tiles.o
python3 imports.py
"$Z" cc -target arm-freestanding-eabi -mcpu=strongarm1100 -marm -c imports.S -o build/imports.o
"$Z" ld.lld --gc-sections --emit-relocs -T ce.ld arm/*.o build/{headless,title_io,render,platform_common,ce_main,ce_video,ce_audio,heap,memory,stdio_ce,libc_more,inflate_small,tiles,rt,imports}.o -o build/game.elf
python3 elf2ce.py build/game.elf OTTDARM.EXE
