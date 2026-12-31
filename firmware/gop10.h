#include <Protocol/GraphicsOutput.h>
typedef EFI_GRAPHICS_OUTPUT_PROTOCOL GOP;
typedef EFI_GRAPHICS_OUTPUT_MODE_INFORMATION INFO;
typedef EFI_GRAPHICS_OUTPUT_BLT_PIXEL PIX;
static INFO display={0,720,1280,PixelBitMask,{0xff0000,0xff00,0xff,0},720};
static EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE cfg={1,0,&display,sizeof(INFO),0x90001000,720*1280*3};
static EFI_STATUS queryg(GOP*p,UINT32 m,UINTN*sz,INFO**v){
 if(!sz||!v||m)return EFI_INVALID_PARAMETER;
 *sz=sizeof(INFO);EFI_STATUS r=B->AllocatePool(EfiBootServicesData,*sz,(VOID**)v);if(!r)**v=display;return r;
}
static EFI_STATUS setg(GOP*p,UINT32 m){if(m)return EFI_UNSUPPORTED;fill(0,0,720*1280*3,0);return OK;}
static EFI_STATUS blit(GOP*p,PIX*b,EFI_GRAPHICS_OUTPUT_BLT_OPERATION op,UINTN x,UINTN y,UINTN u,UINTN v,UINTN w,UINTN h,UINTN step){
 if(op>=EfiGraphicsOutputBltOperationMax||!w||!h||w>720||h>1280||(!b&&op!=EfiBltVideoToVideo))return EFI_INVALID_PARAMETER;
 BOOLEAN rd=op==EfiBltVideoToVideo||op==EfiBltVideoToBltBuffer;
 BOOLEAN wr=op!=EfiBltVideoToBltBuffer;
 if((rd&&(x>720-w||y>1280-h))||(wr&&(u>720-w||v>1280-h)))return EFI_INVALID_PARAMETER;
 if(!step)step=w*4;
 for(UINTN j=0;j<h;j++)for(UINTN i=0;i<w;i++){
  UINTN a=rd&&wr&&u>x?w-1-i:i,c=rd&&wr&&v>y?h-1-j:j;
  volatile UINT8 *src=rd?FB+((y+c)*720+x+a)*3:(UINT8*)b+(op==EfiBltVideoFill?0:(y+c)*step+(x+a)*4);
  volatile UINT8 *dst=wr?FB+((v+c)*720+u+a)*3:(UINT8*)b+(v+c)*step+(u+a)*4;
  dst[0]=src[0];dst[1]=src[1];dst[2]=src[2];if(!wr)dst[3]=0;
 }
 return OK;
}
static GOP graphics={queryg,setg,blit,&cfg};
static EFI_GUID gg=EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
static UINT8 displaypath[24]={1,4,20,0,0x44,0x49,0x45,0x47,0x4f,0x47,0x4f,0x50,0x37,0x32,0x30,0x58,0x31,0x32,0x38,0x30,127,255,4,0};
static EFI_STATUS launch(void){
 if(mounted)return mounted;
 static CHAR16 name[]=L"\\EFI\\BOOT\\BOOTAA64.EFI";
 UINT8 d[70+sizeof(name)];copy(d,hdpath,62);d[62]=4;d[63]=4;d[64]=sizeof(name)+4;d[65]=0;
 copy(d+66,name,sizeof(name));copy(d+66+sizeof(name),path0+20,4);
 EFI_HANDLE child=NULL;
 phase=1;EFI_STATUS r=B->LoadImage(FALSE,self,(VOID*)d,NULL,0,&child);
 out(NULL,L"ARM64 LoadImage ");hex(r);
 if(r)return r;
 out(NULL,L"Starting ARM64 boot manager...\r\n");
 phase=2;r=B->StartImage(child,NULL,NULL);phase=3;
 out(NULL,L"ARM64 returned ");hex(r);return r;
}
