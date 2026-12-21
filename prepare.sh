#!/bin/bash
set -eu
cd "$(dirname "$0")"
printf '3222591ada73032ac4252aa04aed6e4017885fcb1153a799472ba6437277a88e  openttd-0.4.8-source.tar.gz\n' | sha256sum -c -
mkdir -p engine/table run
tar xzf openttd-0.4.8-source.tar.gz -C engine --strip-components=1
cp generated/endian_target.h generated/rev.c engine/
cp generated/table/strings.h engine/table/
python3 patch_upstream.py engine
python3 convert_title.py engine/data/opntitle.dat run/TITLE.DAT
python3 gen_title_hashes.py

cp engine/data/{canalsw,autorail,openttd,dosdummy}.grf run/
cp engine/data/nsignalsw.grf run/nsignal.grf
cp engine/data/trkfoundw.grf run/trkfound.grf
(
    cd engine
    cp endian_target.h endian_host.h
    gcc -std=gnu99 -fgnu89-inline -fcommon -O2 strgen/strgen.c -o strgen/strgen
    ./strgen/strgen lang/english.txt
    cp lang/english.lng ../run/ENGLISH.LNG
)
# Keep modification notices in the patched tree without shifting line numbers.
python3 - <<'PY'
import pathlib,tarfile
with tarfile.open('openttd-0.4.8-source.tar.gz') as tar:
    for m in tar:
        if m.isfile() and m.name.endswith(('.c','.h')):
            p = pathlib.Path('engine') / m.name.split('/',1)[1]
            if p.is_file() and p.read_bytes()!=tar.extractfile(m).read():
                with p.open('ab') as f:
                    f.write(b'\n/* Modified for the HP 620LX port, Stage09 distribution, 2026-12-21. See patch_upstream.py and generated/. */\n')
PY
