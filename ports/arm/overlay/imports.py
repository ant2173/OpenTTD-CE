from pathlib import Path
import subprocess
names=sorted(Path("imports.txt").read_text().split())
assert all(n[0].isupper() for n in names),names
a=['.syntax unified','.arm','.text']
for n in names:
 a += [f'.global {n}',f'.type {n},%function',f'{n}:','ldr ip, [pc, #0]','ldr pc, [ip]',f'.word _iat_{n}']
a += ['.section .idata,"aw"','.balign 4','.global _import_start,_import_end,_iat_start,_iat_end','_import_start:','.long _ilt - 0x10000,0,0,_dll - 0x10000,_iat_start - 0x10000','.space 20','_ilt:']
a += [f'.long _name_{n} - 0x10000' for n in names]+['.long 0','_iat_start:']
for n in names:a += [f'_iat_{n}: .long _name_{n} - 0x10000']
a+=['.long 0','_iat_end:', '_dll: .asciz "COREDLL.dll"']
for n in names:a += ['.balign 2',f'_name_{n}: .short 0',f'.asciz "{n}"']
a += ['_import_end:']
Path('imports.S').write_text('\n'.join(a)+'\n')
