#!/bin/bash
set -eu
cd "$(dirname "$0")"
export ZIG=${ZIG:-zig}
bash prepare.sh
mkdir -p build arm
bash runtime.sh
FLAGS=(-target arm-freestanding-eabi -mcpu=strongarm1100 -marm -O2 -std=gnu99 -fgnu89-inline -fcommon -ffreestanding -fno-builtin -fno-strict-aliasing -fshort-wchar -ffunction-sections -fdata-sections -DLZO_NO_SYS_TYPES_H -include ctype.h -Iinclude -Iengine)
while IFS= read -r f; do
 obj="arm/${f//\//_}"
 "$ZIG" cc "${FLAGS[@]}" -c "engine/$f" -o "$obj.o" 2>"$obj.log" || { cat "$obj.log"; exit 1; }
done < sources.txt
bash link.sh
python3 package_device.py
