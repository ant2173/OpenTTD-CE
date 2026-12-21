#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build/host
flags=(-DHP_HOST_TEST -O2 -g -std=gnu99 -fgnu89-inline -fcommon -fno-strict-aliasing -ffunction-sections -fdata-sections -DLZO_NO_SYS_TYPES_H -include ctype.h -idirafter engine)
if [ "${INJECT_READ_FAULT:-0}" = 1 ]; then flags+=(-DHP_INJECT_READ_FAULT); fi
while IFS= read -r f; do
  gcc "${flags[@]}" -c "engine/$f" -o "build/host/${f//\//_}.o" 2>"build/host/${f//\//_}.log" || { echo "FAIL $f"; cat "build/host/${f//\//_}.log"; exit 1; }
done < sources.txt
for f in headless title_io render platform_common host_main inflate_small; do gcc "${flags[@]}" -c "src/$f.c" -o "build/host/$f.o"; done
gcc -Wl,--gc-sections -o build/host/sim build/host/*.o
./build/host/sim
