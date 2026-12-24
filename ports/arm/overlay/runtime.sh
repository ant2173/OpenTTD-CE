set -eu
Z=${ZIG:-zig}
lib=$("$Z" env | python3 -c 'import json,sys;print(json.load(sys.stdin)["lib_dir"])')
mkdir -p build/rt
cp -r "$lib/compiler_rt" "$lib/compiler_rt.zig" build/rt/
sed -i 's/bx lr/mov pc, lr/g' build/rt/compiler_rt/{count0bits,arm}.zig
"$Z" build-obj build/rt/compiler_rt.zig -target arm-freestanding-eabi -mcpu strongarm1100 -O ReleaseSmall -ffunction-sections -fno-compiler-rt -femit-bin=build/rt.o
