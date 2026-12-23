"""Package the HP 620LX and Jornada 680 beta from known OpenTTD files only."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
out = root / 'dist' / 'OpenTTD-CE-v0.2.0-beta1-SH3.zip'
out.parent.mkdir(exist_ok=True)
files = {'HPC10.EXE': 'HPC10.EXE', 'README.md': 'README.TXT',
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
    z.writestr('OpenTTD-CE/savegame/', b'')
tmp.replace(out)
print(out)
