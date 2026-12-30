#include <Protocol/Cpu.h>
typedef EFI_CPU_ARCH_PROTOCOL CPU;
static EFI_GUID cpuGuid=EFI_CPU_ARCH_PROTOCOL_GUID;
// The boot tables in start12.S provide fixed WB and Device mappings.
static BOOLEAN wbRange(UINT64 a,UINT64 n){
 if(!n||n>0x40000000ULL)return FALSE;
 return (a>=0x40000000ULL && a<0x80000000ULL && a+n<=0x80000000ULL)||
 (a>=0xa1000000ULL && a<0xa9000000ULL && a+n<=0xa9000000ULL);
}
static EFI_STATUS flushCpu(CPU*c,EFI_PHYSICAL_ADDRESS a,UINT64 n,EFI_CPU_FLUSH_TYPE type){
 if(!n)return EFI_SUCCESS;
 if(!wbRange(a,n)||type>=EfiCpuMaxFlushType)return EFI_UNSUPPORTED;
 UINT64 ctr;__asm__ volatile("mrs %0,ctr_el0":"=r"(ctr));
 UINT64 step=4ULL<<((ctr>>16)&15);
 for(UINT64 i=a&~(step-1);i<a+n;i+=step){
  if(type==EfiCpuFlushTypeWriteBack)__asm__ volatile("dc cvac,%0"::"r"(i):"memory");
  else __asm__ volatile("dc civac,%0"::"r"(i):"memory");
 }
 __asm__ volatile("dsb sy":::"memory");return EFI_SUCCESS;
}
static EFI_STATUS enableCpu(CPU*c){return EFI_UNSUPPORTED;}
static EFI_STATUS disableCpu(CPU*c){__asm__ volatile("msr daifset,#2":::"memory");return EFI_SUCCESS;}
static EFI_STATUS irqState(CPU*c,BOOLEAN*s){
 if(!s)return EFI_INVALID_PARAMETER;UINT64 d;__asm__ volatile("mrs %0,daif":"=r"(d));*s=!(d&128);return EFI_SUCCESS;
}
static EFI_STATUS initCpu(CPU*c,EFI_CPU_INIT_TYPE t){return EFI_UNSUPPORTED;}
static EFI_STATUS irqHook(CPU*c,EFI_EXCEPTION_TYPE t,EFI_CPU_INTERRUPT_HANDLER h){return EFI_UNSUPPORTED;}
static EFI_STATUS timerCpu(CPU*c,UINT32 i,UINT64*v,UINT64*p){
 if(i||!v)return EFI_INVALID_PARAMETER;
 UINT64 hz;__asm__ volatile("mrs %0,cntfrq_el0":"=r"(hz));if(!hz)return EFI_UNSUPPORTED;
 *v=count();if(p)*p=1000000000000000ULL/hz;return EFI_SUCCESS;
}
static EFI_STATUS memCpu(CPU*c,EFI_PHYSICAL_ADDRESS a,UINT64 n,UINT64 attr){
 if(!n||a+n<a||((a|n)&4095))return EFI_INVALID_PARAMETER;
 if(!wbRange(a,n))return EFI_UNSUPPORTED;
 if(attr==EFI_MEMORY_WB||!attr)return EFI_SUCCESS;
 return EFI_UNSUPPORTED;
}
static CPU cpu={flushCpu,enableCpu,disableCpu,irqState,initCpu,irqHook,timerCpu,memCpu,1,64};
