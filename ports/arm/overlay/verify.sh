#!/bin/bash
set -eu
for i in '720 ok' '820 ok' 'SIG ok' '720 fallback' 'SIG nogx' '820 missing' '720 focus'; do
 echo "$i"
 python3 arm_smoke.py $i >"build/${i// /-}.txt"
done
gcc -O3 -fno-strict-aliasing validate_video.c -o build/validate_video
build/validate_video
python3 memory_test.py
