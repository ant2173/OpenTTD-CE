"""Package the ARM alpha from known OpenTTD files only."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
out = root / 'dist' / 'OpenTTD-CE-v0.3.0-alpha1-PocketPC-P02.zip'
out.parent.mkdir(exist_ok=True)
files = {"ZIG-LICENSE.txt":"ZIG-LICENSE.TXT", "TESTING.txt":"TESTING.TXT", 'OTTDARM.EXE': 'OTTDP02.EXE', 'README.md': 'README.TXT',
         'COPYING': 'COPYING.TXT', 'CREDITS.md': 'CREDITS.TXT'}
for name in ('ENGLISH.LNG', 'TITLE.DAT', 'autorail.grf', 'canalsw.grf',
             'dosdummy.grf', 'nsignal.grf', 'openttd.grf', 'trkfound.grf'):
    files['run/' + name] = name.upper()
tmp = out.with_suffix('.tmp')
with ZipFile(tmp, 'w', ZIP_DEFLATED, compresslevel=9) as z:
    for local, target in files.items():
        data = (root / local).read_bytes()
        if target.endswith('.TXT'):
            data = data.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
        z.writestr('OpenTTD-CE/' + target, data)
    z.writestr('OpenTTD-CE/logs/', b'')
    z.writestr('OpenTTD-CE/savegame/', b'')
tmp.replace(out)
print(out)
