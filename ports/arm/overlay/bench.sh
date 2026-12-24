set -e
ZIG=${ZIG:-zig}
"$ZIG" cc -target arm-freestanding-eabi -mcpu=strongarm1100 -marm -c src/tiles.S -o build/tiles.o
for name in old new; do
 h=src/dirty.h
 extra=-DNEW; if [ "$name" = old ];then extra=;fi
 if [ "$name" = old ];then h=baseline_A01.h;fi
 "$ZIG" cc -target arm-freestanding-eabi -mcpu=strongarm1100 -marm -O2 -ffreestanding -fno-builtin -fno-strict-aliasing $extra -DHEADER=\"$h\" -c bench.c -o build/bench.o
 "$ZIG" ld.lld -Ttext=0x10000 --gc-sections -e run build/bench.o build/tiles.o build/rt.o -o build/$name.elf
done
