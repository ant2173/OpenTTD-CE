from unicorn import *
from unicorn.arm_const import *
from elftools.elf.elffile import ELFFile
import struct,sys,numpy as np
buf=open('build/test.bin','rb').read()
N=640*240
def bench(name,mode):
 with open('build/'+name+'.elf','rb') as f:
  e=ELFFile(f);sym={s.name:s['st_value'] for s in e.get_section_by_name('.symtab').iter_symbols()}
  u=Uc(UC_ARCH_ARM,UC_MODE_ARM);u.ctl_set_cpu_model(UC_CPU_ARM_SA1110)
  u.mem_map(0x1000,0x400000)
  for s in e.iter_segments():
   if s['p_type']=='PT_LOAD' and s['p_filesz']:u.mem_write(s['p_vaddr'],s.data())
 counter=[0]
 def hook(u,a,size,arg):counter[0]+=size//4
 u.hook_add(UC_HOOK_BLOCK,hook)
 result=[]
 for i in range(len(buf)//(1008+N)):
  data=buf[i*(1008+N):(i+1)*(1008+N)]
  u.mem_write(0x100000,data)
  for reg,v in [(UC_ARM_REG_SP,0x3ff000),(UC_ARM_REG_R0,0x200000),(UC_ARM_REG_R1,0x100000),(UC_ARM_REG_R2,mode),(UC_ARM_REG_LR,0x3f0000)]:u.reg_write(reg,v)
  counter[0]=0
  u.emu_start(sym['run'],0x3f0000)
  l,r,t,b=struct.unpack('<4I',u.mem_read(sym['result'],16))
  pal=np.frombuffer(data[240:1008],np.uint8).reshape(-1,3).astype(np.uint16)
  lut=((pal[:,0]&248)<<8)|((pal[:,1]&252)<<3)|(pal[:,2]>>3)
  expected=lut[np.frombuffer(data[1008:],np.uint8)].reshape(-1,640)
  raw=bytes(u.mem_read(0x200000,N*2))
  assert raw==(expected if mode==1 else expected[::-1]).tobytes(),(name,i)
  area=(r-l)*(b-t) if r else 0
  if name=='new' and mode!=1:area=struct.unpack('<I',u.mem_read(sym['result']+16,4))[0]
  result.append((counter[0],area))
 a=np.array(result)
 for j,k in [(0,96),(12,48),(48,80),(80,96)]:print(name,mode,j,k,a[j:k].sum(axis=0),flush=True)
for m in [3,1]:
 for n in sys.argv[1:]:bench(n,m)
