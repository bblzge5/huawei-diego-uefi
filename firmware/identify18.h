static UINT32 initstat,awakeirq,ocr;
static void settle(void){for(volatile UINT32 i=0;i<180000;i++)__asm__ volatile("nop");}
static BOOLEAN lines(void){
 R8(0x2f)=6;SYNC();
 for(UINT32 i=0;i<200000;i++)if(!(R8(0x2f)&6)){R32(0x30)=0x03ff8033;stopped=FALSE;return TRUE;}
 return FALSE;
}
// Only identity/status and volatile bus initialization commands, never CMD6 or data writes.
static BOOLEAN identify(UINT32 c){
 UINT32 arg=0,flags=0;
 switch(c){
 case 0:break;
 case 1:arg=0x40ff8000;flags=2;break;
 case 2:flags=9;break;
 case 3:case 13:arg=0x20000;flags=0x1a;break;
 default:return FALSE;
 }
 stage=0x300+c*16;
 if(!idle())return FALSE;
 R32(0x30)=0x03ff8033;R32(8)=arg;R16(12)=0;SYNC();
 R16(14)=(c<<8)|flags;SYNC();stage++;
 BOOLEAN done=waitbits(1);
 if(c==0){
  // Retain the exact last poll, including simultaneous error/completion bits.
  irq18=irq;wait18=done?1:((irq&0xffff8000U)?2:3);
  clk18=R16(0x2c);bus18=R32(0x24);
 }
 if(!done)return FALSE;
 resp=R32(16);R16(0x30)=1;SYNC();stage++;
 return (c!=3&&c!=13)||!(resp&0xfdffa080U);
}
static BOOLEAN slow(void){
 stage=0x401;
 if(!lines())return FALSE;
 R16(0x2c)=0;SYNC();
 R32(0x10c)=vendor&~0x003c0300U;
 R16(0x3e)=hc2&~7U;R8(0x28)=0;SYNC();
 R16(0x2c)=0x81;SYNC();
 for(UINT32 i=0;i<200000;i++)if(R16(0x2c)&2)break;
 stage=0x402;if(!(R16(0x2c)&2))return FALSE;
 R16(0x2c)=0x85;SYNC();settle();
 clockreg=R16(0x2c);ctl=R32(0x28);hc2=R16(0x3e);vendor=R32(0x10c);
 if(!identify(0))return FALSE;
 settle();
 for(int i=0;i<250;i++){
  if(!identify(1))return FALSE;
  ocr=resp;if(ocr&0x80000000U)break;settle();
 }
 stage=0x313;if((ocr&0xc0000000)!=0xc0000000)return FALSE;
 if(!identify(2)||!identify(3)||!issue(7,0x20000,NULL))return FALSE;
 return TRUE;
}
static BOOLEAN bringup(void){
 settle();
 if(identify(13)){
  initstat=resp;
  if(((resp>>9)&15)==4)return TRUE;
  if(((resp>>9)&15)==3&&issue(7,0x20000,NULL))return TRUE;
 }else if(lines()&&issue(5,0x20000,NULL)){
  settle();if(issue(7,0x20000,NULL))return TRUE;
 }
 awakeirq=irq;
 return slow();
}
