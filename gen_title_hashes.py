#!/usr/bin/env python3
"""Generate diagnostic reference block hashes from the unmodified OTTN data."""
from pathlib import Path
p=Path(__file__).resolve().parent
data=(p/'run/TITLE.DAT').read_bytes()
assert data[:4]==b'OTTN'
def fnv(data):
    h=2166136261
    for b in data: h=((h^b)*16777619)&0xffffffff
    return h
payload=data[8:]
hashes=[fnv(payload[i:i+8192]) for i in range(0,len(payload),8192)]
(p/'generated/title_hashes.h').write_text(
    '/* Generated from exact TITLE.DAT; offsets start after its 8-byte header. */\n'
    f'#define HP_TITLE_SIZE {len(data)}u\n#define HP_TITLE_BLOCK 8192u\n'
    'static const unsigned title_hashes[] = {\n'+
    ''.join(f'    0x{v:08x}u,\n' for v in hashes)+'};\n')
print(f'{len(hashes)} verified-reference blocks; {len(data)} file bytes')
