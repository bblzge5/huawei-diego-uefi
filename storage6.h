#include <Protocol/SimpleFileSystem.h>
static UINT8 scratch[524288];
static EFI_STATUS bulk=EFI_NOT_STARTED,volumeStatus=EFI_NOT_STARTED;
static UINT32 actual,fsbits;
static void inspect_storage(void){
 if(stage!=0x600)return;
 for(UINTN i=1;i<exposed;i++){
  Disk*d=disks+i;BIO*b=&d->io;
  if(get32(d->path+9)!=30)continue;
  out(NULL,L"Checking 512 KiB of lk2nd...\r\n");
  bulk=b->ReadBlocks(b,b->Media->MediaId,0,sizeof(scratch),scratch);
  if(bulk)return;
  actual=crc(scratch,sizeof(scratch));
  if(actual!=0xe1f0bd46U){bulk=EFI_CRC_ERROR;return;}
 }
 if(bulk)return;
 for(UINTN i=1;i<exposed;i++){
  Disk*d=disks+i;BIO*b=&d->io;
  if(get32(d->path+9)!=21)continue;
  volumeStatus=b->ReadBlocks(b,b->Media->MediaId,0,512,scratch);if(volumeStatus)return;
  if(scratch[510]!=0x55||scratch[511]!=0xaa||scratch[11]!=0||scratch[12]!=2||!scratch[13]){volumeStatus=EFI_UNSUPPORTED;return;}
  fsbits=equal(scratch+82,(UINT8*)"FAT32",5)?32:equal(scratch+54,(UINT8*)"FAT16",5)?16:0;
  if(!fsbits){volumeStatus=EFI_UNSUPPORTED;return;}
  EFI_GUID g=EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs=NULL;
  out(NULL,L"Read-only FAT volume probe\r\n");
  B->ConnectController(d->handle,NULL,NULL,FALSE);
  volumeStatus=B->HandleProtocol(d->handle,&g,(VOID**)&fs);
  if(volumeStatus)return;
  EFI_FILE_PROTOCOL*root=NULL;
  volumeStatus=fs->OpenVolume(fs,&root);if(volumeStatus)return;
  UINTN n=4096;
  volumeStatus=root->Read(root,&n,scratch);
  if(!volumeStatus&&!n)volumeStatus=EFI_NOT_FOUND;
  root->Close(root);return;
 }
}
static void showStorage(void){
 if(!bulk)out(NULL,L"eMMC 512 KiB CRC OK\r\n");else if(bulk!=EFI_NOT_STARTED){detail(L"Read status ",bulk);detail(L"CRC ",actual);}
 if(!volumeStatus)out(NULL,fsbits==32?L"eMMC FAT32 root OK\r\n":L"eMMC FAT16 root OK\r\n");
 else if(volumeStatus!=EFI_NOT_STARTED)detail(L"FAT status ",volumeStatus);
}
