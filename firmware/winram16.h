#include <Protocol/BlockIo.h>
#include <Protocol/SimpleFileSystem.h>
typedef EFI_BLOCK_IO_PROTOCOL BIO;
static UINT8 *disk;
static UINT32 readbe(UINT8*p){return (p[0]<<24)|(p[1]<<16)|(p[2]<<8)|p[3];}
static BOOLEAN eq(UINT8*p,CHAR8*s){while(*s){if(*s++!=*p++)return FALSE;}return TRUE;}
static UINT64 prop(UINT8*b,CHAR8*key){
 UINTN charsKey=1;while(key[charsKey-1])charsKey++;if(readbe(b)!=0xd00dfeed)return 0;
 UINT32 size=readbe(b+4),pos=readbe(b+8),str=readbe(b+12);
 if(size>0x200000||size<40||str>=size)return 0;
 while(pos<=size-12){
  UINT32 k=readbe(b+pos);pos+=4;
  if(k==1){while(pos<size&&b[pos])pos++;pos=(pos+4)&~3;}
  else if(k==3){
   UINT32 len=readbe(b+pos),off=readbe(b+pos+4);pos+=8;
   if(len>size-pos||off>=size-str)return 0;
   if((len==4||len==8)&&size-str-off>=charsKey&&eq(b+str+off,key))return readbe(b+pos+len-4);
   pos+=(len+3)&~3;
  }else if(k!=2&&k!=4)return 0;
 }
 return 0;
}
static EFI_STATUS resetmedia(BIO*p,BOOLEAN v){return OK;}
static EFI_STATUS loadmedia(BIO*p,UINT32 id,EFI_LBA l,UINTN n,VOID*v){
 if(id!=1)return EFI_MEDIA_CHANGED;
 if(n%512)return EFI_BAD_BUFFER_SIZE;
 if(!v||l>p->Media->LastBlock||n/512>p->Media->LastBlock+1-l)return EFI_INVALID_PARAMETER;
 copy(v,disk+l*512,n);return OK;
}
static EFI_STATUS noWrite(BIO*p,UINT32 id,EFI_LBA l,UINTN n,VOID*v){return EFI_WRITE_PROTECTED;}
static EFI_STATUS noFlush(BIO*p){return OK;}
static EFI_BLOCK_IO_MEDIA media={.MediaId=1,.MediaPresent=1,.ReadOnly=1,.BlockSize=512,.IoAlign=1};
static BIO blk={EFI_BLOCK_IO_PROTOCOL_REVISION,&media,resetmedia,loadmedia,noWrite,noFlush};
static EFI_GUID bg=EFI_BLOCK_IO_PROTOCOL_GUID,dp=EFI_DEVICE_PATH_PROTOCOL_GUID,fg=EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
static UINT8 path0[24]={1,4,20,0,0x44,0x49,0x45,0x47,0x4f,0x50,0x45,0x41,0x41,0x36,0x34,0x52,0x41,0x4d,0x30,0x31,127,255,4,0};
#include "part10.h"
static EFI_HANDLE dev;
static EFI_STATUS mount(void){
 UINT64 ptr=*(volatile UINT64*)0xa0e00040ULL;
 if(ptr<0x40000000||ptr>=0x50000000)return EFI_INVALID_PARAMETER;
 UINT64 a=prop((UINT8*)ptr,"linux,initrd-start"),z=prop((UINT8*)ptr,"linux,initrd-end");
 out(NULL,L"Initrd base ");hex(a);out(NULL,L"Initrd end ");hex(z);
#include "crc16.h"
#include "join12.inc"
 disk=(UINT8*)a;if(!eq(disk+3,"DIEGO   ")||!eq(disk+82,"FAT32   "))return EFI_VOLUME_CORRUPTED;
 media.LastBlock=(z-a)/512-1;
 EFI_STATUS r=partition();if(r)return r;r=B->InstallMultipleProtocolInterfaces(&dev,&dp,hdpath,&bg,&blk,NULL);
 if(r)return r;B->ConnectController(dev,NULL,NULL,FALSE);
 EFI_SIMPLE_FILE_SYSTEM_PROTOCOL*fs=NULL;r=B->HandleProtocol(dev,&fg,(VOID**)&fs);if(r)return r;
 EFI_FILE_PROTOCOL*root=NULL,*f=NULL;r=fs->OpenVolume(fs,&root);if(r)return r;
 r=root->Open(root,&f,L"\\EFI\\BOOT\\BOOTAA64.EFI",EFI_FILE_MODE_READ,0);
 if(!r)f->Close(f);root->Close(root);return r;
}








