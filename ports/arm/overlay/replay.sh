#!/bin/bash
set -eu
cd "$(dirname "$0")"
# The 96-frame comparison uses the host's deterministic two-tick fixture.
python3 capture.py
gcc -DHP_HOST_TEST -O2 -std=gnu99 -fgnu89-inline -fcommon -fno-strict-aliasing -ffunction-sections -fdata-sections -DLZO_NO_SYS_TYPES_H -include ctype.h -Isrc -idirafter engine -c build/capture.c -o build/cap.o
objects=()
for f in build/host/*.o; do
 if [ "$f" != build/host/host_main.o ]; then objects+=("$f"); fi
done
gcc -Wl,--gc-sections -o build/capture build/cap.o "${objects[@]}"
HP_W=640 HP_H=240 HP_WORLD=6 HP_SCROLL=1 CAPTURE=build/test.bin build/capture >build/cap.log
bash bench.sh
python3 bench.py old new
