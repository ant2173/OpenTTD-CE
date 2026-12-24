"""Exercise actual linked ARM copy/fill routines, including scrolling overlap."""
import struct,subprocess
from unicorn import *
from unicorn.arm_const import *
from elftools.elf.elffile import ELFFile
u=Uc(UC_ARCH_ARM,UC_MODE_ARM)
u.ctl_set_cpu_model(UC_CPU_ARM_SA1100)
u.mem_map(0x10000,0x800000)
with open('build/game.elf','rb') as f:
 e=ELFFile(f)
 sym={s.name:s['st_value'] for s in e.get_section_by_name('.symtab').iter_symbols()}
 for s in e.iter_segments():
  if s['p_type']=='PT_LOAD' and s['p_filesz']:u.mem_write(s['p_vaddr'],s.data())
base=0x700000
data=bytes((i*33+(i>>4))&255 for i in range(8192));runs=0
for n in (0,1,15,31,32,95,96,97,99,111,127,128,161,624,639,640,800,1537):
 for alignment in range(4):
  for offset in (-128,-32,-8,-4,-1,0,1,4,8,32,128,2048,9999):
   a=2256+alignment;b=a+offset
   want=bytearray(data)
   if offset==9999:
    fn='memset';want[a:a+n]=bytes([183])*n;arg=183
   else:
    fn='memcpy' if offset==2048 else 'memmove';want[a:a+n]=want[b:b+n];arg=base+b
   u.mem_write(base,data)
   for reg,v in [(UC_ARM_REG_SP,0x7ff000),(UC_ARM_REG_R0,base+a),(UC_ARM_REG_R1,arg),(UC_ARM_REG_R2,n),(UC_ARM_REG_LR,0x7f0000)]:u.reg_write(reg,v)
   u.emu_start(sym[fn],0x7f0000,count=100000)
   assert u.reg_read(UC_ARM_REG_R0)==base+a and u.mem_read(base,len(data))==want,(fn,n,offset,alignment)
   runs+=1
print('ARM memory cases passed',runs)
