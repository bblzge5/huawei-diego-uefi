#include <Protocol/BlockIo.h>
// MSM8940 SDCC1. Retain lk2nd timing and tuning. No DMA or media writes.
#define SD ((UINTN)0x07824900)
#define HC (*(volatile UINT32*)0x07824078ULL)
#define R32(n) (*(volatile UINT32*)(SD+(n)))
#define R16(n) (*(volatile UINT16*)(SD+(n)))
#define R8(n) (*(volatile UINT8*)(SD+(n)))
#define SYNC() __asm__ volatile("dsb sy":::"memory")
#define SECTORS (31268536320ULL/512)
static UINT32 hc2,vendor,power;
static UINT32 stage,irq,resp,clockreg,ctl,pre,oldhc,parts,exposed;
static UINT8 table[128*128],hdr[512],again[512];
static BOOLEAN stopped=FALSE;
static void detail(CHAR16 *label,UINT64 x){out(NULL,label);hex(x);}
static BOOLEAN waitbits(UINT32 wanted){
 for(UINT32 i=0;i<1500000;i++){
  irq=R32(0x30);
  if(irq&0xffff8000U)return FALSE;
  if((irq&wanted)==wanted)return TRUE;
 }
 return FALSE;
}
static BOOLEAN idle(void){
 for(UINT32 i=0;i<1500000;i++)if(!((pre=R32(0x24))&3))return TRUE;
 return FALSE;
}
static BOOLEAN issue(UINT32 cmd,UINT32 arg,UINT8*dst){
 if(stopped||!((cmd==5||cmd==7)?(arg==0x20000&&!dst):(cmd==17&&dst&&arg<SECTORS)))return FALSE;
 stage=cmd*16;
 if(!idle())goto fail;
 R32(0x30)=0x03ff8033;
 if(dst){R16(4)=512;R16(6)=1;}
 R32(8)=arg;R16(12)=dst?0x10:0;
 SYNC();
 R16(14)=(cmd<<8)|(dst?0x3a:0x1b);
 SYNC();stage++;
 if(!waitbits(1))goto fail;
 resp=R32(16);R16(0x30)=1;stage++;
 if(resp&0xfdffa080U)goto fail;
 if(dst){
  if(!waitbits(32))goto fail;
  R16(0x30)=32;
  for(int i=0;i<512;i+=4){UINT32 x=R32(0x20);for(int j=0;j<4;j++)dst[i+j]=x>>(8*j);}
 }
 stage++;
 if(!waitbits(2))goto fail;
 R16(0x30)=2;SYNC();stage++;
 if(!idle())goto fail;
 return TRUE;
fail: stopped=TRUE;return FALSE;
}
static UINT32 get32(const UINT8*p){return p[0]|(p[1]<<8)|(p[2]<<16)|((UINT32)p[3]<<24);}
static UINT64 get64(const UINT8*p){return get32(p)|((UINT64)get32(p+4)<<32);}
static UINT32 crc(UINT8 *p,UINTN n){
 UINT32 v=~0U;for(UINTN i=0;i<n;i++){v^=p[i];for(int j=0;j<8;j++)v=(v>>1)^((v&1)?0xedb88320U:0);}return ~v;
}
static BOOLEAN equal(const UINT8*a,const UINT8*b,UINTN n){while(n--)if(*a++!=*b++)return FALSE;return TRUE;}
typedef EFI_BLOCK_IO_PROTOCOL BIO;
typedef struct {BIO io;EFI_BLOCK_IO_MEDIA media;EFI_HANDLE handle;UINT64 first;UINT8 path[52];} Disk;
static Disk disks[12];
static EFI_STATUS resetdisk(BIO*p,BOOLEAN ext){return stopped?EFI_DEVICE_ERROR:OK;}
static EFI_STATUS readblocks(BIO*p,UINT32 id,EFI_LBA l,UINTN n,VOID*buf){
 if(id!=p->Media->MediaId)return EFI_MEDIA_CHANGED;
 if(!n)return OK;
 if(n%512)return EFI_BAD_BUFFER_SIZE;
 if(!buf||l>p->Media->LastBlock||n/512-1>p->Media->LastBlock-l)return EFI_INVALID_PARAMETER;
 UINT32 saved=stage;
 for(UINTN i=0;i<n;i+=512)if(!issue(17,((Disk*)p)->first+l+i/512,(UINT8*)buf+i))return EFI_DEVICE_ERROR;
 stage=saved;
 return OK;
}
static EFI_STATUS readonly(BIO*p,UINT32 id,EFI_LBA l,UINTN n,VOID*v){return EFI_WRITE_PROTECTED;}
static EFI_STATUS flush(BIO*p){return OK;}
static EFI_GUID bg=EFI_BLOCK_IO_PROTOCOL_GUID,dpg=EFI_DEVICE_PATH_PROTOCOL_GUID;
static BOOLEAN expose(UINT32 index,UINT8*e){
 if(exposed>=12)return FALSE;
 Disk*d=&disks[exposed];
 d->first=e?get64(e+32):0;
 d->media.MediaId=index+1;d->media.MediaPresent=TRUE;d->media.LogicalPartition=e!=NULL;
 d->media.ReadOnly=TRUE;d->media.BlockSize=512;d->media.IoAlign=1;
 d->media.LastBlock=e?get64(e+40)-d->first:SECTORS-1;
 d->io.Revision=EFI_BLOCK_IO_PROTOCOL_REVISION;d->io.Media=&d->media;d->io.Reset=resetdisk;
 d->io.ReadBlocks=readblocks;d->io.WriteBlocks=readonly;d->io.FlushBlocks=flush;
 UINT8*q=d->path;q[0]=3;q[1]=MSG_EMMC_DP;q[2]=5;q+=5;
 if(e){
  q[0]=4;q[1]=1;q[2]=42;copy(q+4,&index,4);copy(q+8,&d->first,8);
  UINT64 len=d->media.LastBlock+1;copy(q+16,&len,8);copy(q+24,e+16,16);q[40]=2;q[41]=2;q+=42;
 }
 q[0]=127;q[1]=255;q[2]=4;
 if(B->InstallMultipleProtocolInterfaces(&d->handle,&dpg,d->path,&bg,&d->io,NULL))return FALSE;
 exposed++;return TRUE;
}
static BOOLEAN named(UINT8*e,CHAR16*s){return equal(e+56,(UINT8*)s,chars(s)*2);}
#include "identify.h"
static BOOLEAN initdisk(void){
 stage=1;out(NULL,L"SDCC1 host\r\n");oldhc=HC;
 if(oldhc==0xffffffff)return FALSE;
 HC=oldhc|1;SYNC();
 stage=2;ctl=R32(0x28);clockreg=R16(0x2c);pre=R32(0x24);
 hc2=R16(0x3e);vendor=R32(0x10c);
 if(!(HC&1)||!(clockreg&1)||pre==0xffffffff)return FALSE;
 if(!(ctl&0x100)){
  // Restore only the settings observed live in lk2nd on this device.
  stage=0x21;
  if((ctl&0xffff)!=0x30 || !(R32(0x40)&0x04000000))return FALSE;
  volatile UINT32 *pm=(volatile UINT32*)0x078240dcULL;
  power=pm[0]&15;
  if(power){pm[2]=power;SYNC();pm[3]=((power&3)?1:0)|((power&12)?4:0);SYNC();}
  R8(0x29)=0xa;SYNC();R8(0x29)=0xb;SYNC();
  for(UINT32 n=0;n<250000;n++){power=pm[0]&15;if(power&1)break;}
  if(power){pm[2]=power;SYNC();pm[3]=((power&3)?1:0)|((power&12)?4:0);SYNC();}
  stage=0x22;ctl=R32(0x28);if((ctl&0xff00)!=0xb00)return FALSE;
 }
 if(!(clockreg&4)){R16(0x2c)=clockreg|4;SYNC();}
 stage=3;clockreg=R16(0x2c);if((clockreg&7)!=7)return FALSE;
 R32(0x38)=0;R32(0x34)=0x03ff0033;R8(0x2e)=15;SYNC();
 out(NULL,L"Wake and select\r\n");
 if(!bringup())return FALSE;
 out(NULL,L"Read primary GPT\r\n");
 if(!issue(17,1,hdr)||!issue(17,1,again))return FALSE;
 stage=0x201;if(!equal(hdr,again,512)||get64(hdr)!=0x5452415020494645ULL)return FALSE;
 UINT32 size=get32(hdr+12),check=get32(hdr+16),count=get32(hdr+80);
 if(size<92||size>512||!count||count>128||get32(hdr+84)!=128)return FALSE;
 for(int j=16;j<20;j++)hdr[j]=0;
 stage=0x202;if(crc(hdr,size)!=check||get64(hdr+24)!=1||get64(hdr+72)!=2)return FALSE;
 UINT64 min=get64(hdr+40),max=get64(hdr+48),backup=get64(hdr+32);
 if(min<2+(count+3)/4||max>=backup||backup>=SECTORS||min>max)return FALSE;
 for(UINT32 i=0;i<(count+3)/4;i++)if(!issue(17,2+i,table+512*i))return FALSE;
 stage=0x203;if(crc(table,128*count)!=get32(hdr+88))return FALSE;
 for(UINT32 i=0;i<count;i++){
  UINT8*e=table+128*i;if(!get64(e)&&!get64(e+8))continue;
  UINT64 a=get64(e+32),b=get64(e+40);if(a<min||b>max||a>b)return FALSE;
  for(UINT32 j=0;j<i;j++){UINT8*f=table+128*j;if((get64(f)||get64(f+8))&&a<=get64(f+40)&&b>=get64(f+32))return FALSE;}
  parts++;
 }
 stage=0x204;if(!parts||!expose(0,NULL))return FALSE;
 for(UINT32 i=0;i<count;i++){
  UINT8*e=table+128*i;if(!get64(e)&&!get64(e+8))continue;
  if((i==20&&named(e,L"modem"))||named(e,L"boot")||named(e,L"system")||named(e,L"userdata")||get64(e)==0x11d2f81fc12a7328ULL)
    if(!expose(i+1,e))return FALSE;
 }
 stage=0x205;
 if(disks[0].io.ReadBlocks(&disks[0].io,1,1,512,hdr)||!equal(hdr,again,512))return FALSE;
 stage=0x600;return TRUE;
}
static void report(void){
 if(stage==0x600){out(NULL,L"eMMC RO / GPT CRC OK / BlockIO OK\r\n");detail(L"GPT partitions (hex) ",parts);detail(L"Block handles (hex) ",exposed);}
 else if(stage){detail(L"SDCC1 stop (hex) ",stage);detail(L"HC ",oldhc);detail(L"Host ",ctl);detail(L"Clock ",clockreg);detail(L"State ",pre);detail(L"IRQ ",irq);detail(L"R1 ",resp);detail(L"HC2 ",hc2);detail(L"Vendor ",vendor);detail(L"Power ",power);detail(L"First ",initstat);detail(L"Wake ",awakeirq);detail(L"OCR ",ocr);}
}
