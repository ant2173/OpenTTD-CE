# Emulate a relocated CE application, using only the test run/ folder as data.
from unicorn import *
from unicorn.arm_const import *
import pefile,struct,sys,io,os
from pathlib import Path
device=sys.argv[1]
case=sys.argv[2] if len(sys.argv)>2 else 'ok' 
w,h,bpp,cpu=240,320,16,UC_CPU_ARM_SA1110
p=pefile.PE('OTTDARM.EXE')
base=0x40000
p.relocate_image(base)
u=Uc(UC_ARCH_ARM,UC_MODE_ARM);u.ctl_set_cpu_model(cpu)
u.mem_map(base,0x600000);u.mem_write(base,p.get_memory_mapped_image())
u.mem_map(0x700000,0x100000);u.reg_write(UC_ARM_REG_SP,0x7fffe0)
u.mem_map(0x800000,0x10000)
u.mem_map(0x900000,((w*h*bpp//8+4095)//4096)*4096)
u.mem_map(0xa00000,0x26000)
files={f.name.lower():f.read_bytes() for f in Path('run').glob('*') if f.is_file()}
files['ppc0000.log']=b'keep'
if case=='missing':del files['trg1r.grf']
import subprocess
sym={l.split()[2]:int(l.split()[0],16)+base-65536 for l in subprocess.check_output(['nm','build/game.elf']).decode().splitlines() if len(l.split())==3}
assigned=set();sip=[];sounds=[];func={};handles={};timer=1000;phase=0;done=False;proc=0;frames=0;log=[];seq=[];last=2
def put(a,v):u.mem_write(a,struct.pack('<I',v&0xffffffff))
def get(a):return struct.unpack('<I',u.mem_read(a,4))[0]
def stub(n):
 a=0x800000+len(func)*4;func[a]=n;put(a,0xe1a0f00e);return a
for i in p.DIRECTORY_ENTRY_IMPORT[0].imports:put(i.address,stub(i.name.decode()))
def wide(a):
 b=bytearray()
 while True:
  x=u.mem_read(a,2)
  if x==b'\0\0':break
  b+=x;a+=2
 return b.decode('utf-16-le')
def hook(u,addr,size,_):
 global timer,phase,done,proc,frames,last
 f=func[addr];a,b,c,d=[u.reg_read(UC_ARM_REG_R0+i) for i in range(4)]
 sp=u.reg_read(UC_ARM_REG_SP);v=1
 if f=='GetModuleFileNameW':
  s='\\CF\\OTTDARM.EXE';u.mem_write(b,(s+'\0').encode('utf-16-le'));v=len(s)
 elif f=='GetSystemMetrics':v=[w,h][a]
 elif f=='GetDeviceCaps':v=bpp
 elif f=='GetLastError':v=last
 elif f=='LoadLibraryW':v=0 if case=='nogx' else 1
 elif f=='GetProcAddressW':
  name=wide(b).split('@')[0].strip('?')
  v=stub(name) if name.startswith('GX') or name=='sndPlaySoundW' or (case!='nogx' and name in ('SHSetAppKeyWndAssoc','SipShowIM','SipGetInfo','SetWindowPos')) else 0
 elif f=='SHSetAppKeyWndAssoc':
  assert 193<=a<=196
  if b:assigned.add(a)
  else:assigned.remove(a)
 elif f=='SipShowIM':sip.append(a)
 elif f=='SipGetInfo':
  assert get(a)==48
  put(a+4,1);put(a+28,240)
 elif f=='sndPlaySoundW':
  if a:sounds.append(phase)
 elif f=='GXGetDisplayProperties':u.mem_write(a,struct.pack('<6i',w,h,2,w*2,16,160))
 elif f=='GXBeginDraw':v=0 if case=='fallback' else 0xa00000
 elif f=='GXEndDraw':frames+=1
 elif f=='GetForegroundWindow' and case=='focus' and phase==6:v=2
 elif f=='GetTickCount':timer+=1;v=timer
 elif f=='Sleep':timer+=a
 elif f=='MessageBoxW':print('MSG',wide(b),flush=True)
 elif f=='FindFirstFileW':v=-1
 elif f=='CreateFileW':
  n=wide(a).lower().split('\\')[-1];mode=get(sp)
  if (mode==3 and n not in files) or (mode==1 and n in files):v=-1;last=80 if mode==1 else 2
  else:
   v=len(handles)+100
   handles[v]=(n,io.BytesIO(b'' if mode in (1,2) else files.get(n,b'')),b&0x40000000)
 elif f=='CloseHandle':
  n,o,wr=handles[a]
  if wr:files[n]=o.getvalue()
 elif f=='SetFilePointer':v=handles[a][1].seek(b if b<2**31 else b-2**32,d)
 elif f=='ReadFile':
  data=handles[a][1].read(c)
  if data:u.mem_write(b,data)
  put(d,len(data))
 elif f=='WriteFile':
  n,o,wr=handles[a];data=bytes(u.mem_read(b,c));o.write(data);put(d,c)
  if n.endswith('.log'):print(data.decode('latin1'),end='',flush=True);log.append(data)
 elif f=='RegisterClassW':proc=get(a+4)
 elif f=='CreateDIBSection':
  assert (get(b+4),get(b+8))==(240,320)
  put(d,0x900000)
 elif f=='BitBlt':
  assert b+ d<=w and c+get(sp)<=h
  if d!=48:frames+=1
  if d==w and get(sp)==h and frames==1:
   Path('build/'+device+'.raw').write_bytes(u.mem_read(0x900000,w*h*bpp//8))
 elif f=='GetAsyncKeyState':v=0xffff8000 if phase==2 and a==86 else 0
 elif f=='PeekMessageW':
  v=0
  if not seq:
   phase+=1
   if phase in (5,7,9):
    x,y={5:(80,216),7:(309,10),9:(10,10)}[phase]
    seq.extend([(0x201,1,((319-x)<<16)|y),(0x202,0,((319-x)<<16)|y)])
   if case=='focus' and phase==6:timer+=65000
   if phase in (7,9):seq.append((256,39,0))
   if phase==3:seq.append((256,76,0))
   if phase==1:
    def tap(x,y):seq.extend([(0x201,1,((319-x)<<16)|y),(0x202,0,((319-x)<<16)|y)])
    tap(154,154);tap(55,155)
   if phase==2:
    # Exercise the effects slider, close the dialog and enter setup.
    def tap(x,y):seq.extend([(0x201,1,((319-x)<<16)|y),(0x202,0,((319-x)<<16)|y)])
    tap(208,47)
    if case!='mute':tap(265,47)
    tap(5,28);tap(75,45)
   if phase==10:
    for vk in (194,195,13):seq.extend([(256,vk,0),(257,vk,0)])
   if phase==11:
    for vk in (193,196):seq.extend([(256,vk,0),(257,vk,0)])
   if phase==8:
    u.emu_stop();return
   if phase in (13,15,17,18):
    x,y={13:(58,10),15:(269,189),17:(269,189),18:(36,37)}[phase]
    seq.extend([(0x201,1,((319-x)<<16)|y),(0x202,0,((319-x)<<16)|y)])
   if phase==16:seq.extend([(258,21,0),(258,65,0),(258,66,0),(258,8,0)])
   if phase==17:assert u.mem_read(sym['_edit_str_buf'],2)==b'A\0'
   if phase>=20:seq.append((16,0,0))
   seq.append(None)
  m=seq.pop(0)
  if m:
   u.mem_write(a,struct.pack('<7I',1,*m,0,0,0));v=1
 elif f=='DispatchMessageW':
  for j,x in enumerate(struct.unpack('<4I',u.mem_read(a,16))):u.reg_write(UC_ARM_REG_R0+j,x)
  u.reg_write(UC_ARM_REG_PC,proc);return
 elif f=='ExitThread':done=True;u.emu_stop()
 u.reg_write(UC_ARM_REG_R0,v&0xffffffff)
u.hook_add(UC_HOOK_CODE,hook,None,begin=0x800000,end=0x80ffff)
try:
 u.emu_start(base+p.OPTIONAL_HEADER.AddressOfEntryPoint,0,timeout=120000000)
 if phase==8 and not done:
  ctx=u.context_save()
  assert get(sym['_map_size'])==4096
  def snap():return u.mem_read(get(sym['_m']),4096*8)
  before=snap()
  for mode in (1,0):
   u.mem_write(0x80c000,b'./savegame/ARMTEST.SAV\x00')
   u.reg_write(UC_ARM_REG_R0,0x80c000);u.reg_write(UC_ARM_REG_R1,mode)
   u.reg_write(UC_ARM_REG_LR,0x80d000)
   u.emu_start(sym['SaveOrLoad'],0x80d000,timeout=60000000)
   print('SaveOrLoad mode/result',mode,u.reg_read(UC_ARM_REG_R0))
   assert u.reg_read(UC_ARM_REG_R0)==0
   if mode:u.mem_write(get(sym['_m'])+20,b'\x7f')
   u.context_restore(ctx)
  assert before==snap()
  print('ARM SAVE/LOAD PASS',flush=True)
  u.reg_write(UC_ARM_REG_R0,0)
  u.emu_start(u.reg_read(UC_ARM_REG_LR),0,timeout=60000000)
finally:print('PC LR',*[hex(u.reg_read(k)-base+65536) for k in (UC_ARM_REG_PC,UC_ARM_REG_LR)],'phase',phase,frames)
assert files['ppc0000.log']==b'keep'
actual=files['ppc0001.log']
assert done and actual==b''.join(log)
if case=='focus':
 assert b'Lost focus' in actual and b'Focus restored' in actual
 assert b'65000' not in actual
if case=='missing':
 assert b'Missing or empty TRG1R.GRF' in actual and b'NORMAL EXIT' not in actual
 sys.exit()


assert b'INTERVAL GDI ms' in actual and b'P99=' in actual
if case=='ok':
 for key in (193,194,195,196,13):assert ('Pocket VK: '+str(key)).encode() in actual
 assert b'Transparency enabled: 1' in actual and b'Presentation failures: 0' in actual
assert b'SAVE PASS' in actual and b'LOAD PASS' in actual
if case=='mute':assert not sounds
else:assert sounds
assert done and frames and b'NORMAL EXIT' in b''.join(log) and b'USER REPORT' in b''.join(log)

print('Audio calls',sounds,'SIP',sip,'keys left',assigned)
assert not assigned and b'Brightness: 2' in actual
assert b'Effects volume: 100' in actual and b'Effects volume: 0\r' in actual
if case=='ok':
 assert b'App keys bound mask: 15' in actual
 assert sip==[1,0] and b'SIP inset: 80' in actual
