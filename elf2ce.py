#!/usr/bin/env python3
"""Convert a fixed-address SH3 ELF with retained absolute relocations into CE PE32.
R_SH_DIR32 in .text/.data becomes IMAGE_REL_BASED_HIGHLOW. .idata is RVA-only.
No support for arbitrary ELF shared libs or C++ exception unwinding."""
import struct as S,sys,collections,pathlib
b=pathlib.Path(sys.argv[1]).read_bytes(); assert b[:6]==b'\x7fELF\x01\x01'
U=lambda fmt,off:S.unpack_from('<'+fmt,b,off)
entry=U('I',24)[0];shoff=U('I',32)[0];shents,num,shstr=U('HHH',46)
sh=[U('IIIIIIIIII',shoff+i*shents) for i in range(num)];tab=b[sh[shstr][4]:sh[shstr][4]+sh[shstr][5]]
name=lambda i:tab[sh[i][0]:].split(b'\0')[0].decode();ss={name(i):s for i,s in enumerate(sh)}
base=0x10000; align=lambda n,a:(n+a-1)&~(a-1)
def raw(s):return b[s[4]:s[4]+s[5]]
secs=[]
for n,flags in [('.text',0x60000020),('.data',0xc0000040),('.bss',0xc0000080),('.idata',0xc0000040)]:
 if n not in ss or not ss[n][5]:continue
 s=ss[n]; backed=(n=='.bss' and '--backed-bss' in sys.argv[3:]);secs.append((n,s[3]-base,s[5],bytes(s[5]) if backed else (b'' if s[1]==8 else raw(s)),0xc0000040 if backed else flags))
rel=collections.defaultdict(set); types=collections.Counter();
for n in ('.rela.text','.rela.data'):
 if n not in ss:continue
 for off,info,add in S.iter_unpack('<IIi',raw(ss[n])):
  typ=info&255;types[typ]+=1
  if typ==1:
   r=off-base;rel[r&~4095].add(0x3000|(r&4095))
  elif typ not in (2,):raise ValueError(('unhandled relocation',typ))
rb=b''
for page,rs in sorted(rel.items()):
 r=sorted(rs);r += [0]*(len(r)%2);rb+=S.pack('<II',page,8+len(r)*2)+S.pack('<'+'H'*len(r),*r)
rva=align(max(s[1]+s[2] for s in secs),4096);secs.append(('.reloc',rva,len(rb),rb,0x42000040))
# PE32 Windows CE GUI (9), target 2.0. Optional 'legacy' uses PalmGB's early header.
# PE loader may require .pdata for exception dispatch; this program does not use SEH.
hdrlen=align(0x80+24+224+40*len(secs),512);out=bytearray(hdrlen);out[:2]=b'MZ';S.pack_into('<I',out,0x3c,0x80);out[0x80:0x84]=b'PE\0\0';S.pack_into('<HHIIIHH',out,0x84,0x1a2,len(secs),0,0,0,224,0x010e)
p=0x98;S.pack_into('<HBB',out,p,0x10b,5,0);sizes=[align(len(s[3]),512) if s[3] else 0 for s in secs];S.pack_into('<IIIIII',out,p+4,sizes[0],sum(sz for sz,s in zip(sizes,secs) if s[4]&0x40),sum(align(s[2],512) for s in secs if s[4]&0x80),entry-base,secs[0][1],next((s[1] for s in secs if s[0]=='.data'),0));S.pack_into('<III',out,p+28,base,4096,512);legacy='--legacy' in sys.argv[3:];S.pack_into('<HHHHHH',out,p+40,4,0,0,0,4 if legacy else 2,0)
S.pack_into('<III',out,p+52,0,align(rva+len(rb),4096),hdrlen);S.pack_into('<IHH',out,p+64,0,4 if legacy else 9,0);S.pack_into('<IIIIII',out,p+72,0x100000,0x1000,0x100000,0x1000,0,16)
id=next(s for s in secs if s[0]=='.idata');S.pack_into('<II',out,p+96+8,id[1],id[2]);S.pack_into('<II',out,p+96+5*8,rva,len(rb))
# IAT descriptor: one DLL, first thunk offset. count names until null.
ft=S.unpack_from('<I',id[3],16)[0];j=ft-id[1];k=j
while S.unpack_from('<I',id[3],k)[0]:k+=4
S.pack_into('<II',out,p+96+12*8,ft,k-j+4)
for i,(s,sz) in enumerate(zip(secs,sizes)):
 n,va,vs,blob,flags=s;off=len(out) if sz else 0;S.pack_into('<8sIIIIIIHHI',out,p+224+40*i,n.encode(),vs,va,sz,off,0,0,0,0,flags)
 if sz:out.extend(blob+b'\0'*(sz-len(blob)))
pathlib.Path(sys.argv[2]).write_bytes(out);print('PE',len(out),'bytes; entry',hex(entry),'relocations',sum(map(len,rel.values())),'types',types,'IAT entries',(k-j)//4)
