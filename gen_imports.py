from pathlib import Path
import sys
# GNU SH ABI -> Microsoft Windows CE SH3 integer/pointer ABI.
# Microsoft requires 16 bytes of register home space even for zero arguments.
arity={'GetModuleHandleW':1,'GetModuleFileNameW':3,'MessageBoxW':4,'ExitThread':1,'LocalAlloc':2,'LocalFree':1,'CreateFileW':7,'GetFileSize':2,'ReadFile':5,'SetFilePointer':4,'CloseHandle':1,'GetDC':1,'ReleaseDC':2,'CreateCompatibleDC':1,'CreateDIBSection':6,'SelectObject':2,'DeleteObject':1,'DeleteDC':1,'BitBlt':9,'GetStockObject':1,'GetDeviceCaps':2,'GetAsyncKeyState':1,'GetTickCount':0,'Sleep':1,'RegisterClassW':1,'CreateWindowExW':12,'ShowWindow':2,'UpdateWindow':1,'DestroyWindow':1,'DefWindowProcW':4,'PeekMessageW':5,'TranslateMessage':1,'DispatchMessageW':1,'GetForegroundWindow':0,'SetWindowTextW':2}
arity.update({'CreateDirectoryW':2,'SetKMode':1,'ClientToScreen':2,'SetPixel':4,'GetPixel':3,'WriteFile':5,'LoadLibraryW':1,'GetProcAddressW':2})
arity.update({"FindFirstFileW":2,"FindNextFileW":2,"FindClose":1,"SendMessageW":4,"GetWindowTextW":3,"SetFocus":1})
arity.update({"sndPlaySoundW":2})
names=Path(sys.argv[1] if len(sys.argv)>1 else 'imports.txt').read_text().split(); a=['.section .text.ceimports,"ax"'];
for n in names:
 extra=max(0,arity[n]-4); frame=16+4*extra
 a += [f'.global _{n}',f'_{n}:',' sts.l pr,@-r15',f' add #-{frame},r15']
 if extra:
  a+=[' mov r15,r1',f' add #{frame+4},r1']
  for i in range(extra):a += [' mov.l @r1+,r2',f' mov.l r2,@({16+4*i},r15)']
 a += [' mov.l 1f,r0',' mov.l @r0,r0',' jsr @r0',' nop',f' add #{frame},r15',' lds.l @r15+,pr',' rts',' nop','.balign 4',f'1: .long _iat_{n}']
a += ['.section .idata,"aw"','.balign 4','.global _import_start,_import_end,_iat_start,_iat_end','_import_start:','.long _ilt - 0x10000,0,0,_dll - 0x10000,_iat_start - 0x10000','.space 20','_ilt:']
a += [f'.long _name_{n} - 0x10000' for n in names]+['.long 0','_iat_start:']
for n in names:a += [f'_iat_{n}: .long _name_{n} - 0x10000']
a+=['.long 0','_iat_end:', '_dll: .asciz "COREDLL.dll"']
for n in names:a += ['.balign 2',f'_name_{n}: .short 0',f'.asciz "{n}"']
a += ['_import_end:']
Path(sys.argv[2] if len(sys.argv)>2 else 'src/imports.S').write_text('\n'.join(a)+'\n')
