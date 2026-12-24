#!/bin/bash
set -eu
gcc -O3 -fno-strict-aliasing validate_video.c -o build/validate_video
build/validate_video
python3 memory_test.py
for test in ok mute missing focus nogx; do
 python3 arm_smoke.py H3660 "$test" > "build/P02-$test.log"
 echo "H3660 $test passed"
done
