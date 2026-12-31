def psci(u,num,ctx):
 fn=u.reg_read(UC_ARM64_REG_X0)
 print('SMC',num,hex(fn),hex(u.reg_read(UC_ARM64_REG_X1)))
 if num!=13: u.emu_stop();return
 u.reg_write(UC_ARM64_REG_X0,{0x84000000:0x10000,0x8400000a:0}.get(fn,0xffffffff))
uc.hook_add(UC_HOOK_INTR,psci)
