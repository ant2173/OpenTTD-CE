#!/bin/bash
set -eu
mkdir -p build
sh-elf-gcc -m3 -ml -O2 -ffreestanding -fno-builtin -fno-strict-aliasing -DHPC_SH3 -Iinclude -nostdlib -Wl,-Ttext=0x1000,-e,_start tests/start.S tests/sh3.c src/memory.c src/sh3.S -lgcc -o build/sh3check.elf
sh-elf-run -E little build/sh3check.elf
echo SH3-PASS
