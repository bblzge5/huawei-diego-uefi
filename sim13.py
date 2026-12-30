from image7 import *
from unicorn import *
from unicorn.arm64_const import *
from capstone import *
uc=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
uc.ctl_set_cpu_model(UC_CPU_ARM64_A53);uc.mem_map(0x105b000,4096);uc.mem_write(0x105b004,b'\x01');uc.mem_map(0xa0e00000,4096);uc.mem_map(base,top-base);uc.mem_map(0x90000000,0x400000)
entry,items=build()

entry=0x40080000;uc.mem_map(0x40000000,0x2000000);uc.mem_write(entry,P('pe.bin').read_bytes())
uc.reg_write(UC_ARM64_REG_SP,top-32);uc.reg_write(UC_ARM64_REG_X0,base);uc.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
import sys
b=P("winram.fat").read_bytes()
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
def logs(uc,access,addr,size,value,ctx):
 print(chr(value&255),end='',flush=True)
uc.hook_add(UC_HOOK_MEM_WRITE,logs,begin=0x90300000,end=0x90300003)
exec(open("psci9.py").read())
try:uc.emu_start(entry,0,timeout=52000000)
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
