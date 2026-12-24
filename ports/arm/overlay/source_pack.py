from zipfile import ZipFile, ZIP_DEFLATED
from pathlib import Path
root=Path('.')
files='BUILD.md README.md TESTING.txt COPYING CREDITS.md ZIG-LICENSE.txt build_arm.sh prepare.sh runtime.sh link.sh build_host.sh verify.sh sources.txt imports.txt ce.ld openttd-0.4.8-source.tar.gz arm_smoke.py validate_video.c baseline_A01.h capture.py bench.py bench.sh bench.c memory_test.py replay.sh imports.py patch_upstream.py gen_title_hashes.py convert_title.py elf2ce.py package_device.py source_pack.py'.split()
with ZipFile('dist/OpenTTD-CE-v0.3.0-alpha1-ARM-A02-source.zip','w',ZIP_DEFLATED,compresslevel=9) as z:
 for p in [Path(f) for f in files]+[p for name in ('src','include','generated') for p in sorted(Path(name).rglob('*')) if p.is_file() and p.name not in ('hp2d.h','sh3.S')]:
  z.write(p,'OpenTTD-CE/'+str(p))
