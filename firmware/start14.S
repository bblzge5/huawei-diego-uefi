.section .head,"ax"
.global _start
_start:
 b begin
 nop
 .quad 0x80000,0x600000,0
 .space 24
 .ascii "ARM\x64"
 .long 0
.macro band offset,color
 movz x3,#0x9000,lsl #16
 add x3,x3,#(1+\offset),lsl #12
 mov x4,#16384
 mov w5,#\color
1: str w5,[x3],#4
 subs x4,x4,#1
 b.ne 1b
 dsb sy
.endm
.macro loadblob name,addr
 adrp x3,\name
 add x3,x3,:lo12:\name
 movz x4,#\addr,lsl #16
 adrp x5,\name\()end
 add x5,x5,:lo12:\name\()end
1: ldp x6,x7,[x3],#16
 stp x6,x7,[x4],#16
 cmp x3,x5
 b.lo 1b
.endm
.macro mark num
 movz x9,#0xa0e0,lsl #16
 movz w10,#0xD1E6,lsl #16
 movk w10,#\num
 str w10,[x9]
 dsb sy
.endm
.macro pause
 mov x11,#0x4000000
1: subs x11,x11,#1
 b.ne 1b
.endm
begin:
 mark 1
 str x0,[x9,#64]
 msr daifset,#15
 band 0,-1
 pause
 mrs x22,CurrentEL
 cmp x22,#4
 b.eq el1
 cmp x22,#8
 b.ne halt
 mov x0,#0x80000000
 msr hcr_el2,x0
 msr cptr_el2,xzr
 mov x0,#3
 msr cnthctl_el2,x0
 msr cntvoff_el2,xzr
 mov x0,#0x3c5
 msr spsr_el2,x0
 adr x0,el1
 msr elr_el2,x0
 eret
el1:
 msr spsel,#1
 movz x0,#0xa900,lsl #16
 mov sp,x0
 adr x0,vectors
 msr vbar_el1,x0
 mov x0,#0x300000
 msr cpacr_el1,x0
 isb
 mark 2
#include "import12.inc"
 loadblob hob,0xa100
 loadblob core,0xa800
 loadblob volume,0xa810
 loadblob font,0xa860

 mark 3
 band 16,0x55555555
 pause
 // 32-bit IPA, 4 KiB granules. Use device memory below DRAM.
 movz x8,#0xa850,lsl #16
 mov x1,#0
 // Map only SDCC1 at 07824000 as Device-nGnRnE, execute-never.
 add x12,x8,#2,lsl #12
 mov x13,x12
 mov x14,#512
8: stp xzr,xzr,[x13],#16
 subs x14,x14,#1
 b.ne 8b
 add x1,x12,#3
 str x1,[x8]
 add x13,x12,#4096
 add x1,x13,#3
 str x1,[x12,#480]
 movz x1,#0x782,lsl #16
 movk x1,#0x4403
 movk x1,#0x60,lsl #48
 str x1,[x13,#288]
 mov x1,#0x40000000
 add x1,x1,#0x709
 str x1,[x8,#8]
 add x2,x8,#4096
 add x1,x2,#3
 str x1,[x8,#16]
 str xzr,[x8,#24]
 mov x1,#0x80000000
 mov x4,#0xa1000000
 mov x5,#0xa9000000
 mov x6,#512
2:
 mov x3,#0
 mov x7,#0x90000000
 cmp x1,x7
 b.lo 3f
 mov x7,#0x90400000
 cmp x1,x7
 b.lo 4f
 movz x7,#0xa0e0,lsl #16
 cmp x1,x7
 b.lo 3f
 cmp x1,x5
 b.hs 3f
4: add x3,x1,#0x701
 cmp x1,x4
 b.lo 3f
 cmp x1,x5
 b.hs 3f
 add x3,x3,#8
3:
 str x3,[x2],#8
 add x1,x1,#512,lsl #12
 subs x6,x6,#1
 b.ne 2b
 dsb sy
 mov x0,#0x44
 movk x0,#0xff,lsl #16
 msr mair_el1,x0
 msr ttbr0_el1,x8
 mov x0,#0x3520
 movk x0,#0x80a0,lsl #16
 msr tcr_el1,x0
 isb
 tlbi vmalle1
 ic iallu
 dsb sy
 isb
 mark 4
 mov x0,#0x1800
 movk x0,#0x30d0,lsl #16
 bic x0,x0,#2
 bic x0,x0,#0x80000
 orr x0,x0,#1
 orr x0,x0,#4
 orr x0,x0,#0x1000
 msr sctlr_el1,x0
 isb
 mark 5
 band 32,0xaaaaaaaa
 pause
 mark 6
 movz x0,#0xa100,lsl #16
 movz x1,#0xa801,lsl #16
 movk x1,#0x6bcc
 blr x1
halt:
 wfe
 b halt
.balign 2048
vectors:
.rept 16
 b fault
 .balign 128
.endr
fault:
 mark 99
 mrs x10,esr_el1
 str x10,[x9,#8]
 mrs x10,elr_el1
 str x10,[x9,#16]
 band 48,0xeeeeeeee
 b halt
.macro blob label,file
.balign 16
\label:
.incbin "\file"
.balign 16
\label\()end:
.endm
blob hob,hob.bin
blob core,core.bin
blob volume,volume.bin
blob font,font.bin






