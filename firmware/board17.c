#include <Uefi.h>
#include <Protocol/Bds.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/Metronome.h>
#include <Protocol/Timer.h>
#include <Protocol/DevicePath.h>
#define OK EFI_SUCCESS
#include "clock7.h"
#include "cpu13.h"
#define N 51
#define M 52
#define FONT ((UINT8*)0xa8600000ULL)
#define FB ((volatile UINT8*)0x90001000ULL)
static EFI_SYSTEM_TABLE *S;
static EFI_BOOT_SERVICES *B;
static EFI_HANDLE self;
static EFI_SIMPLE_TEXT_OUTPUT_MODE mode={1,0,7,0,0,1};
static void mark(UINT32 n){*(volatile UINT32*)0xa0e00000ULL=0xD1E60000+n;}
static void debug(int c){*(volatile UINT32*)0x90300000ULL=c;}
static void fill(int row,int col,int n,UINT8 val){
 volatile UINT8 *p=FB+row*2160+col*3;
 while(n--)*p++=val;
}
static void scroll(void){
 if(mode.CursorRow<M)return;
 for(int i=0;i<(M-1)*24*2160;i++)FB[i]=FB[i+24*2160];
 fill((M-1)*24,0,24*2160,0);
 mode.CursorRow=M-1;
}
static EFI_STATUS out(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *p,CHAR16 *s){
 while(*s){
  int c=*s++;debug(c);
  if(c=='>')mark(10); if(c==13){mode.CursorColumn=0;continue;}
  if(c==10){mode.CursorRow++;scroll();continue;}
  if(c==8){if(mode.CursorColumn)mode.CursorColumn--;continue;}
  if(c<32||c>126)c='?';
  for(int j=0;j<24;j++)for(int i=0;i<14;i++)
   fill(mode.CursorRow*24+j,mode.CursorColumn*14+i,3,FONT[(c-32)*336+j*14+i]?250:10);
  if(++mode.CursorColumn==N){mode.CursorColumn=0;mode.CursorRow++;scroll();}
 }
 return OK;
}
static void hex(UINT64 x){CHAR16 buf[18];int n=17;buf[n]=0;do{buf[--n]=L"0123456789ABCDEF"[x&15];x>>=4;}while(x);out(NULL,buf+n);out(NULL,L"\r\n");}
typedef EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL O;
typedef EFI_SIMPLE_TEXT_INPUT_PROTOCOL I;
static UINT64 acstatus,phase;static UINT64 rdstart,rdend,source;static EFI_STATUS result=EFI_NOT_STARTED;
static EFI_STATUS clear(O*p){fill(0,0,1280*2160,0);mode.CursorColumn=mode.CursorRow=0;if(result!=EFI_NOT_STARTED){out(NULL,L"Initrd base ");hex(rdstart);out(NULL,L"Initrd end ");hex(rdend);out(NULL,L"Volume base ");hex(source);out(NULL,L"ACPI status ");hex(acstatus);out(NULL,L"Launch stage ");hex(phase);out(NULL,L"Boot status ");hex(result);}return OK;}
static EFI_STATUS reset(O*p,BOOLEAN b){return clear(p);}
static EFI_STATUS test(O*p,CHAR16*s){return OK;}
static EFI_STATUS query(O*p,UINTN n,UINTN*x,UINTN*y){*x=N;*y=M;return n?EFI_UNSUPPORTED:OK;}
static EFI_STATUS setmode(O*p,UINTN n){return n?EFI_UNSUPPORTED:clear(p);}
static EFI_STATUS attr(O*p,UINTN n){mode.Attribute=n;return OK;}
static EFI_STATUS pos(O*p,UINTN x,UINTN y){if(x>=N||y>=M)return EFI_UNSUPPORTED;mode.CursorColumn=x;mode.CursorRow=y;return OK;}
static EFI_STATUS enable(O*p,BOOLEAN b){mode.CursorVisible=b;return OK;}
static O console={reset,out,test,query,setmode,attr,clear,pos,enable,&mode};
static EFI_STATUS resetin(I*p,BOOLEAN v){return OK;}
#include "keys.h"
static I input={resetin,readkey,NULL};
#include "input.h"
static EFI_TIMER_NOTIFY tick;
static EFI_STATUS regtimer(EFI_TIMER_ARCH_PROTOCOL*p,EFI_TIMER_NOTIFY t){tick=t;return OK;}
static EFI_STATUS settimer(EFI_TIMER_ARCH_PROTOCOL*p,UINT64 t){return OK;}
static EFI_STATUS gettimer(EFI_TIMER_ARCH_PROTOCOL*p,UINT64*t){*t=100000;return OK;}
static EFI_STATUS soft(EFI_TIMER_ARCH_PROTOCOL*p){if(tick)tick(100000);return OK;}
static EFI_TIMER_ARCH_PROTOCOL timer={regtimer,settimer,gettimer,soft};
static void poll(EFI_EVENT ev,VOID*ctx){keys();if(ready&&*queue)B->SignalEvent(ev);else soft(NULL);}
static EFI_STATUS delay(EFI_METRONOME_ARCH_PROTOCOL*p,UINT32 t){UINT64 hz;__asm__ volatile("mrs %0,cntfrq_el0":"=r"(hz));if(!hz)hz=19200000;UINT64 start=count(),span=(hz*t+99999)/100000;while(count()-start<span){__asm__ volatile("yield");}return OK;}
static EFI_METRONOME_ARCH_PROTOCOL metro={delay,100};
#include "vars.h"
#include "winram17.h"
#include "sd15.h"
static UINT32 hBefore17,hAfter17,vAfter17,pAfter17;
#include "acpi17.h"
static EFI_STATUS mounted=EFI_NOT_STARTED;
#include "gop10.h"

static EFI_GUID bdsG=EFI_BDS_ARCH_PROTOCOL_GUID,inG=EFI_SIMPLE_TEXT_INPUT_PROTOCOL_GUID,outG=EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL_GUID,liG=EFI_LOADED_IMAGE_PROTOCOL_GUID,mg=EFI_METRONOME_ARCH_PROTOCOL_GUID,tg=EFI_TIMER_ARCH_PROTOCOL_GUID;
static EFI_DEVICE_PATH_PROTOCOL end={0x7f,0xff,{4,0}};
#include <Guid/EventGroup.h>
static void notified(EFI_EVENT e,VOID *ctx){}
static void signalgroup(EFI_GUID g){
 EFI_EVENT e;
 if(!B->CreateEventEx(EVT_NOTIFY_SIGNAL,TPL_CALLBACK,notified,NULL,&g,&e)){
 B->SignalEvent(e);B->CloseEvent(e);
 }
}
static void entry(EFI_BDS_ARCH_PROTOCOL*p){
 EFI_GUID done=EFI_END_OF_DXE_EVENT_GROUP_GUID;signalgroup(done);
 sdready=initdisk();
 detail(L"v17 GPT parts ",parts);
 if(sdready){
  detail(L"Before CTRL ",R32(0x28));detail(L"Before CLK ",R16(0x2c));
  detail(L"CAP ",R32(0x40));detail(L"PWR IRQ ",*(volatile UINT32*)0x078240dcULL);
  // Probe FF_CLK_SW_RST_DIS only. Keep v15 vendor and clock sequence.
  hBefore17=HC;
  if(hBefore17==0xffffffffU || !(hBefore17&1)){stage=0x1701;sdready=FALSE;}
  else{
   HC=hBefore17|BIT13;SYNC();
   hAfter17=HC;
   if(hAfter17!=hBefore17 && hAfter17!=(hBefore17|BIT13)){stage=0x1702;sdready=FALSE;}
   else sdready=handoff15();
   hAfter17=HC;vAfter17=R32(0x10c);pAfter17=*(volatile UINT32*)0x078240dcULL;
  }
  detail(L"HC before ",hBefore17);detail(L"HC after ",hAfter17);
  detail(L"Vendor after ",vAfter17);detail(L"PWR after ",pAfter17);
  detail(L"Idle CTRL ",R32(0x28));detail(L"Idle CLK ",R16(0x2c));
  detail(L"Present ",R32(0x24));detail(L"CMD0 IRQ ",irq);
 }
 detail(L"SD ready ",sdready);detail(L"SD stage ",stage);delay(&metro,600000);
 out(NULL,L"ACPI ");hex(acstatus=acpi());out(NULL,L"CPU protocol ");hex((UINT64)&cpu);mounted=mount();out(NULL,L"Disk status ");hex(mounted);mark(8);out(NULL,L"Diego EDK II BDS\r\n");
 EFI_HANDLE h=NULL;
 EFI_GUID dpG=EFI_DEVICE_PATH_PROTOCOL_GUID;
 EFI_GUID shG={0x7c04a583,0x9e3e,0x4f1c,{0xad,0x65,0xe0,0x52,0x68,0xd0,0xb4,0xd1}};
 EFI_LOADED_IMAGE_PROTOCOL *me=NULL;EFI_DEVICE_PATH_PROTOCOL *dp=NULL;
 B->HandleProtocol(self,&liG,(VOID**)&me);
 if(!me||B->HandleProtocol(me->DeviceHandle,&dpG,(VOID**)&dp)){out(NULL,L"No FV path\r\n");for(;;);}
 UINT8 path[512];UINTN i=0;
 while(dp->Type!=0x7f){
  UINTN len=dp->Length[0]+256*dp->Length[1];
  if(len<4||i+len>480)for(;;);
  for(UINTN j=0;j<len;j++)path[i++]=((UINT8*)dp)[j];
  dp=(VOID*)((UINT8*)dp+len);
 }
 path[i++]=4;path[i++]=6;path[i++]=20;path[i++]=0;
 for(int j=0;j<16;j++)path[i++]=((UINT8*)&shG)[j];
 for(int j=0;j<4;j++)path[i++]=((UINT8*)&end)[j];
 EFI_STATUS r=B->LoadImage(FALSE,self,(VOID*)path,NULL,0,&h);
 out(NULL,L"LoadImage: ");hex(r);
 if(!EFI_ERROR(r)){
  EFI_LOADED_IMAGE_PROTOCOL *li=NULL;
  if(!B->HandleProtocol(h,&liG,(VOID**)&li)){
   static CHAR16 opt[]=L"Shell.efi -nostartup -nomap";
   li->LoadOptions=opt;li->LoadOptionsSize=sizeof(opt);
  }
  EFI_GUID readyGuid=EFI_EVENT_GROUP_READY_TO_BOOT;signalgroup(readyGuid);
  S->Hdr.CRC32=0;B->CalculateCrc32(S,S->Hdr.HeaderSize,&S->Hdr.CRC32);
  S->RuntimeServices->Hdr.CRC32=0;B->CalculateCrc32(S->RuntimeServices,S->RuntimeServices->Hdr.HeaderSize,&S->RuntimeServices->Hdr.CRC32);result=launch();mark(9);ready=TRUE;queue=commands[2];r=B->StartImage(h,NULL,NULL);
  out(NULL,L"Shell returned: ");hex(r);
 }
 for(;;)__asm__ volatile("wfe");
}
static EFI_BDS_ARCH_PROTOCOL bds={entry};
EFI_STATUS EfiMain(EFI_HANDLE h,EFI_SYSTEM_TABLE*s){
 S=s;B=s->BootServices;self=h;origin=count();s->RuntimeServices->GetTime=clockread;
 mark(7);clear(NULL);out(NULL,L"Diego DXE\r\n");
 s->RuntimeServices->GetVariable=getvar;s->RuntimeServices->SetVariable=setvar;s->RuntimeServices->GetNextVariableName=nextvar;
 B->CreateEvent(EVT_NOTIFY_WAIT,TPL_CALLBACK,poll,NULL,&input.WaitForKey);
 s->FirmwareVendor=L"Diego";s->FirmwareRevision=1;inputx.WaitForKeyEx=input.WaitForKey; EFI_HANDLE ch=NULL;
 B->InstallProtocolInterface(&ch,&inG,EFI_NATIVE_INTERFACE,&input);
 B->InstallProtocolInterface(&ch,&outG,EFI_NATIVE_INTERFACE,&console);
 B->InstallProtocolInterface(&ch,&xg,EFI_NATIVE_INTERFACE,&inputx); B->InstallMultipleProtocolInterfaces(&ch,&gg,&graphics,&dp,displaypath,NULL); s->ConsoleInHandle=s->ConsoleOutHandle=s->StandardErrorHandle=ch;
 s->ConOut=s->StdErr=&console;s->ConIn=&input;
 EFI_STATUS cs=B->InstallProtocolInterface(&h,&cpuGuid,EFI_NATIVE_INTERFACE,&cpu);out(NULL,L"CPU status ");hex(cs);if(cs)return cs;
 B->InstallProtocolInterface(&h,&mg,EFI_NATIVE_INTERFACE,&metro);
 B->InstallProtocolInterface(&h,&tg,EFI_NATIVE_INTERFACE,&timer);
 return B->InstallProtocolInterface(&h,&bdsG,EFI_NATIVE_INTERFACE,&bds);
}


















