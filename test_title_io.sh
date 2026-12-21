#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build/title_test
gcc -O2 src/title_io.c src/test_title_io.c -o build/title_test/normal
gcc -O2 -DHP_INJECT_READ_FAULT src/title_io.c src/test_title_io.c -o build/title_test/injected
build/title_test/normal run/TITLE.DAT | tee build/title_test/normal.log
grep -q 'Verified title blocks: 57' build/title_test/normal.log
grep -q 'Title read recoveries: 0' build/title_test/normal.log
build/title_test/injected run/TITLE.DAT | tee build/title_test/injected.log
grep -q 'Title read recoveries: 1' build/title_test/injected.log
grep -q 'TITLE IO PASS' build/title_test/injected.log
python3 - <<'PY'
from pathlib import Path
data=bytearray(Path('run/TITLE.DAT').read_bytes())
data[1137]^=255
Path('build/title_test/BAD.DAT').write_bytes(data)
PY
if build/title_test/normal build/title_test/BAD.DAT >build/title_test/bad.log 2>&1; then
    echo "ERROR: corrupted file accepted"; exit 1
fi
cat build/title_test/bad.log
grep -q 'TITLE.DAT read integrity failure' build/title_test/bad.log
echo 'ALL TITLE IO TESTS PASS'
