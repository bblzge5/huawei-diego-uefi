from image7 import *
from unicorn import *
from unicorn.arm64_const import *
from capstone import *
uc=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
uc.ctl_set_cpu_model(UC_CPU_ARM64_A53);uc.mem_map(0x105b000,4096);uc.mem_write(0x105b004,b'\x01');uc.mem_map(0xa0e00000,4096);uc.mem_map(base,top-base);uc.mem_map(0x90000000,0x400000)


entry=0x40080000;uc.mem_map(0x40000000,0x2000000);uc.mem_write(entry,P('pe.bin').read_bytes())
uc.reg_write(UC_ARM64_REG_SP,top-32);uc.reg_write(UC_ARM64_REG_X0,base);uc.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
import sys
b=P("win20.fat").read_bytes()
uc.mem_map(0x43000000,0x100000);uc.mem_map(0x43600000,len(b));uc.mem_map(top,0xaea00000-top);uc.mem_write(0xa1100000,b)
uc.mem_map(0x58000000,0x2400000);uc.mem_map(0x60000000,0x20000000)
dt=bytearray(512)
def be(i,*args):struct.pack_into('>'+len(args)*'I',dt,i,*args)
be(0,0xd00dfeed,292,56,256)
be(56,1,0,3,4,0,0x43600000,3,4,19,0x43600800,2,9)
dt[256:256+36]=b'linux,initrd-start\0linux,initrd-end\0'
uc.mem_write(0x43000000,bytes(dt))
uc.reg_write(UC_ARM64_REG_X0,0x43000000)

pc=lambda:uc.reg_read(UC_ARM64_REG_PC)
def bad(uc,access,addr,size,value,ctx):
 print('bad',access,hex(addr),hex(pc()),hex(uc.reg_read(UC_ARM64_REG_LR)));return False
uc.hook_add(UC_HOOK_MEM_INVALID,bad)
output20=bytearray()
def logs(uc,access,addr,size,value,ctx):
 output20.append(value&255)
 print(chr(value&255),end='',flush=True)
uc.hook_add(UC_HOOK_MEM_WRITE,logs,begin=0x90300000,end=0x90300003)
exec(open("psci9.py").read())
import sys,zlib
scenario=sys.argv[1] if len(sys.argv)>1 else 'normal'
commands20=[]
regs=0x07824900
uc.mem_map(0x07824000,4096)
uc.mem_write(0x07824078,pack('I',0x40))
uc.mem_write(regs+0x10c,pack('I',0x102))
uc.mem_write(regs+0x28,pack('II',0x30,0x000f0003))
uc.mem_write(regs+0x24,pack('I',0x1f80000))
uc.mem_write(regs+0x40,pack('I',0x342dc8b2))
uc.mem_write(regs+0xfe,pack('H',0x4202))
uc.mem_write(regs+0x44,pack('I',0x12345678))
trials=[]
table=bytearray(128*128)
for j,name in enumerate(('modem','boot','system','userdata')):
 i=128*[20,29,52,53][j]
 table[i:i+16]=G('0fc63daf-8483-4772-8e79-3d69d8477de4')
 table[i+16:i+32]=bytes([j+1])*16
 table[i+32:i+48]=pack('QQ',131072*(j+1),131072*(j+2)-1)
 table[i+56:i+56+len(name)*2]=name.encode('utf16le' if False else 'utf-16-le')
header=bytearray(pack('8sIIIIQQQQ16sQIII',b'EFI PART',65536,92,0,0,1,61071359,34,61071326,bytes(16),2,128,128,zlib.crc32(table)))
header[16:20]=pack('I',zlib.crc32(header));header.extend(bytes(420))
if scenario=='bad':table[400]^=1
boot=bytes(524288)
cmds=[];fifo=b'';status=0
def io(uc,access,addr,size,value,ctx):
 global fifo,status
 off=addr-regs
 if access==UC_MEM_WRITE:
  if off==0x28 and value==0xc0:
   assert size==1 and commands20[-2:]==[17,0] and not any(uc.mem_read(regs+0x34,8))
   trials.append(value)
   if scenario=='normal':uc.mem_write(regs+0x24,pack('I',0x01fb0000))
   if scenario=='unsafe':uc.mem_write(regs+0x24,pack('I',0x01f80001))
  if off==0x30:status&=~value
  if off==14:
   cmd=value>>8;cmds.append(cmd)
   arg=u(uc.mem_read(regs+8,4),0)
   commands20.append(cmd)
   assert cmd in [0,1,2,3,5,7,13,17]
   assert (cmd==17 and (1<=arg<=33 or 131072<=arg<263168)) or (cmd in [3,5,7,13] and arg==0x20000) or (cmd in [0,2] and not arg) or (cmd==1 and arg==0x40ff8000)
   status=33 if cmd==17 else 1 if cmd==0 else 3
   if cmd==0:
    if scenario=="early" and 17 not in cmds:status=0x18000
    if 17 in cmds:
     if scenario=="error":status=0x18001
     if scenario=="timeout":status=0
   if cmd in (5,13):status=0x18000
   uc.mem_write(regs+16,pack('I',0xc0ff8000 if cmd==1 else 0))
   if cmd==17:
    if arg<34:fifo=header if arg==1 else table[(arg-2)*512:(arg-1)*512]
    elif arg>=262144:
     o=(arg-262144)*512;fifo=boot[o:o+512]
    else:
     fifo=bytearray(512);l=arg-131072
     if l in (0,6):
      fifo[:11]=b'\xeb\x58\x90DIEGO   ';fifo[11:18]=pack('HBHB',512,1,32,2)+b'\0';fifo[21]=248
      fifo[32:40]=pack('II',131072,1024);fifo[44:52]=pack('IHH',2,1,6);fifo[66]=41;fifo[82:90]=b'FAT32   ';fifo[510:]=b'\x55\xaa'
     elif l in (32,1056):fifo[:16]=pack('IIII',0xffffff8,0xffffffff,0xfffffff,0xfffffff)
     elif l==2080:fifo[:12]=b'TEST    TXT\x20'
 elif off==0x2f:uc.mem_write(addr,bytes(1))
 elif off==0x2c:uc.mem_write(addr,pack('H',u(uc.mem_read(addr,2),0,2)|2))
 elif off==0x30:uc.mem_write(addr,pack('I',status))
 elif off==0x20:
  assert size==4 and fifo
  uc.mem_write(addr,bytes(fifo[:4]));fifo=fifo[4:]
  if not fifo:status|=2
uc.hook_add(UC_HOOK_MEM_READ|UC_HOOK_MEM_WRITE,io,begin=regs,end=regs+0x60)

def milestone(uc,access,addr,size,value,ctx):
 if value==0xd1e60018 and scenario!="normal":uc.emu_stop()
uc.hook_add(UC_HOOK_MEM_WRITE,milestone,begin=0xa0e00000,end=0xa0e00003)
try:uc.emu_start(entry,0,timeout=150000000)
except UcError as e: print(e)
print('PC',hex(pc()),'LR',hex(uc.reg_read(UC_ARM64_REG_LR)))
if 0x40000000<=pc()<top:
 for i in Cs(CS_ARCH_ARM64,CS_MODE_ARM).disasm(bytes(uc.mem_read(pc()-16,36)),pc()-16):print(hex(i.address),i.mnemonic,i.op_str)




print(uc.mem_read(0xa8500000,32).hex(),hex(uc.reg_read(UC_ARM64_REG_X0)))
for reg in (1,2):
 print(hex(uc.ctl_get_cpu_model()))
for c in [(3,0,2,0,2),(3,0,2,0,0),(3,0,1,0,0),(3,0,5,2,0),(3,0,6,0,0)]:
 print(c,hex(uc.cpr_read(*c)))












p=int.from_bytes(uc.mem_read(0xa801b7c8,8),'little')
print('DXE cpu slot',hex(p))
if p:print('Memory attribute handler',hex(int.from_bytes(uc.mem_read(p+56,8),'little')))


if scenario=='normal':
 assert b'WinPE disk CRC OK' in output20 and b'ARM64 LoadImage 0' in output20,output20[-500:]
print("Last commands",commands20[-5:])
if scenario in ("normal","error","timeout"):assert commands20[-2:]==[17,0]
exec(open("validate20.py").read())
