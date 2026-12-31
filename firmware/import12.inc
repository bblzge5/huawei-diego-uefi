 // Import the staged FAT image before DXE reuses the download buffer.
 movz x3,#0xa110,lsl #16
 movz x4,#0x4360,lsl #16
 ldr w5,[x3,#32]
 movz w6,#6,lsl #16
 movk w6,#0x8000
 cmp w5,w6
 b.ne missingdisk
 mov x5,#0xd000000
1:
 ldp x6,x7,[x3],#16
 stp x6,x7,[x4],#16
 subs x5,x5,#16
 b.ne 1b
 dsb sy
 b imported
missingdisk:
 str wzr,[x4]
imported:
