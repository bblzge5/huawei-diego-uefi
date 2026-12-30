static CHAR16 *commands[]={L"ver\r",L"memmap -sfo\r",L"map\r",L"drivers\r",L"ver\r"};
static CHAR16 *queue=NULL;
static BOOLEAN ready=FALSE;
static int button=0,sel=0;
static void keys(void){
 if(!ready||*queue)return;
 return;
}
static EFI_STATUS readkey(I*p,EFI_INPUT_KEY*k){
 keys();if(!ready||!*queue)return EFI_NOT_READY;
 k->ScanCode=0;k->UnicodeChar=*queue++;
 return OK;
}
