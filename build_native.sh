#!/bin/bash
set -eu
cd "$(dirname "$0")"
CC=${CC:-sh-elf-gcc}
mkdir -p build/native
FLAGS=(-m3 -ml -O2 -std=gnu99 -fgnu89-inline -fcommon -ffreestanding -fno-builtin -fno-strict-aliasing -fshort-wchar -ffunction-sections -fdata-sections -DLZO_NO_SYS_TYPES_H -include ctype.h -DOTTD_ALIGNMENT -Iinclude -Iengine)
  while IFS= read -r f; do
    "$CC" "${FLAGS[@]}" -c "engine/$f" -o "build/native/${f//\//_}.o" 2>"build/native/${f//\//_}.log" || { echo "FAIL $f"; cat "build/native/${f//\//_}.log"; exit 1; }
  done < sources.txt
for f in headless title_io render platform_common ce_main ce_video ce_audio heap memory stdio_ce libc_more inflate_small; do
    "$CC" "${FLAGS[@]}" -DHPC_SH3 -DHEAP_BYTES=3145728 -c "src/$f.c" -o "build/native/$f.o"
done
"$CC" -m3 -ml -c src/sh3.S -o build/native/sh3.o
python3 gen_imports.py imports.txt build/native/imports.S
"$CC" -m3 -ml -c build/native/imports.S -o build/native/imports.o
"$CC" -m3 -ml -nostdlib -Wl,--gc-sections,--emit-relocs,-T,ce.ld -o build/native/ottd02.elf build/native/*.o -lgcc
python3 elf2ce.py build/native/ottd02.elf HPC10.EXE --backed-bss
