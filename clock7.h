#include "clockbuild.h"
static UINT64 count(void){UINT64 v;__asm__ volatile("mrs %0,cntpct_el0":"=r"(v));return v;}
static UINT64 origin;
static EFI_STATUS clockread(EFI_TIME*t,EFI_TIME_CAPABILITIES*c){
 if(!t)return EFI_INVALID_PARAMETER;
 UINT64 freq;__asm__ volatile("mrs %0,cntfrq_el0":"=r"(freq));if(!freq)freq=19200000;
 UINT64 elapsed=count()-origin,seconds=STARTSEC+elapsed/freq;
 static const UINT8 days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 t->Year=STARTYEAR;t->Month=1;t->Day=1;t->Hour=seconds/3600%24;t->Minute=seconds/60%60;t->Second=seconds%60;
 t->Nanosecond=(elapsed%freq)*1000000000ULL/freq;t->TimeZone=0;t->Daylight=0;t->Pad1=t->Pad2=0;
 UINTN d=seconds/86400;
 for(;;){
 UINTN n=days[t->Month-1]+(t->Month==2&&!(t->Year%4)&&(t->Year%100||!(t->Year%400)));
 if(d<n){t->Day+=d;break;} d-=n;if(++t->Month==13){t->Month=1;t->Year++;}
 }
 if(c){c->Resolution=1;c->Accuracy=0;c->SetsToZero=FALSE;}
 return OK;
}
