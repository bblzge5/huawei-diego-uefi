#include <IndustryStandard/Acpi60.h>
#include <Guid/Acpi.h>
typedef EFI_ACPI_DESCRIPTION_HEADER AH;
typedef EFI_ACPI_6_0_GIC_STRUCTURE GICC;
typedef EFI_ACPI_6_0_GIC_DISTRIBUTOR_STRUCTURE GICD;
static UINT8 complement(VOID*p,UINTN n){
 UINT8 sum=0;for(UINTN i=0;i<n;i++)sum-=((UINT8*)p)[i];return sum;
}
static VOID stamp(VOID*p,CHAR8*sig,UINTN size,UINT8 rev){
 AH*h=p;copy(p,sig,4);h->Length=size;h->Revision=rev;
 copy(h->OemId,"DIEGO ",6);copy(&h->OemTableId,"DIEGO6S ",8);
 h->OemRevision=1;h->CreatorId=SIGNATURE_32('D','G','6','S');h->CreatorRevision=1;
 h->Checksum=complement(p,size);
}
static EFI_STATUS acpi(void){
 EFI_PHYSICAL_ADDRESS addr=0;
 EFI_STATUS status=B->AllocatePages(AllocateAnyPages,EfiACPIReclaimMemory,1,&addr);
 if(status)return status;
 UINT8*p=(UINT8*)addr;B->SetMem(p,4096,0);
 EFI_ACPI_6_0_ROOT_SYSTEM_DESCRIPTION_POINTER*r=(VOID*)p;
 UINT8*x=p+64,*ds=p+512,*m=p+1024;
 EFI_ACPI_6_0_FIXED_ACPI_DESCRIPTION_TABLE*f=(VOID*)(p+160);
 EFI_ACPI_6_0_GENERIC_TIMER_DESCRIPTION_TABLE*t=(VOID*)(p+2048);
 // Scope (_SB) containing eight ACPI0007 devices with integer UIDs.
 UINT8*q=ds+36;
 *q++=0x10;q+=2;copy(q,"_SB_",4);q+=4;
 GICC*g=(VOID*)(m+44);
 for(int i=0;i<8;i++){
  UINT8 dev[]={0x5b,0x82,27,'C','P','U','0'+i,8,'_','H','I','D',13,'A','C','P','I','0','0','0','7',0,8,'_','U','I','D',10,i};
  dev[2]=sizeof(dev)-2;copy(q,dev,sizeof(dev));q+=sizeof(dev);
  g[i].Type=11;g[i].Length=sizeof(GICC);g[i].CPUInterfaceNumber=i;g[i].AcpiProcessorUid=i;
  g[i].Flags=1;g[i].PhysicalBaseAddress=0xb002000;g[i].MPIDR=(i/4)*256+i%4;
 }

 // Diagnostic-only ACPI instance. No resources or driver. Keep visible on SD failure.
 {
  static UINT8 diag[]={0x5b,0x82,0,0,'D','G','2','0',
   8,'_','H','I','D',13,'D','G','O','0','0','2','0',0,
   8,'_','U','I','D',13,
   'R',0,'S',0,0,0,0,'F',0,'W',0,'T',0,'H',0,0,'P',0,'V',0,0,0,0,'B',0,0,0,0,0,0,0,0,'A',0,0,0,0,0,0,0,0,'X',0,0,0,0,0,0,0,0,'K',0,0,0,0,0,0,0,0,'L',0,0};
  _Static_assert(sizeof(diag)==90,"AML diagnostic device length");
  UINT8*id=diag+28;
  UINT32 fields[]={sdready,stage,phase20,wait20,trial20,host20,pwr20,ver20,end20,post20,ext20,cap20,last20};
  UINT8 widths[]={1,4,1,1,1,2,1,4,8,8,8,8,1};
  for(int j=0;j<13;j++){
   id++;
   for(int i=widths[j]-1;i>=0;i--)*id++="0123456789ABCDEF"[(fields[j]>>(4*i))&15];
  }
  diag[2]=0x40|((sizeof(diag)-2)&15);diag[3]=(sizeof(diag)-2)>>4;copy(q,diag,sizeof(diag));q+=sizeof(diag);
 }
 // Generic SDHCI, DT hc_mem and GIC SPI 123 (GSI 155).
 if(sdready){
  static UINT8 dev[]={0x5b,0x82,0,0,'S','D','H','1',
   8,'_','H','I','D',13,'P','N','P','0','D','4','0',0,
   8,'_','U','I','D',1,
   8,'_','C','R','S',0x11,0x1a,0x0a,0x17,
   0x86,9,0,1,0,0x49,0x82,7,0,5,0,0,
   0x89,6,0,1,1,155,0,0,0,0x79,0,
   // Integrated slot 0, function 0. No separate card-detect GPIO.
   0x5b,0x82,17,'E','M','M','C',8,'_','A','D','R',0,8,'_','R','M','V',0};
  _Static_assert(sizeof(dev)==79,"SDH1 with eMMC child");
  dev[2]=0x40|((sizeof(dev)-2)&15);dev[3]=(sizeof(dev)-2)>>4;copy(q,dev,sizeof(dev));q+=sizeof(dev);
 }
 if(q>m)return EFI_BAD_BUFFER_SIZE;
 UINTN size=q-ds-37;ds[37]=64|(size&15);ds[38]=size>>4;stamp(ds,"DSDT",q-ds,2);
 GICD*d=(VOID*)(g+8);d->Type=12;d->Length=sizeof(GICD);d->PhysicalBaseAddress=0xb000000;d->GicVersion=2;
 stamp(m,"APIC",44+8*sizeof(GICC)+sizeof(GICD),3);
 f->Flags=BIT20;f->ArmBootArch=1;f->XDsdt=(UINT64)ds;stamp(f,"FACP",sizeof(*f),6);
 t->CntControlBasePhysicalAddress=t->CntReadBasePhysicalAddress=~0ULL;
 t->SecurePL1TimerGSIV=18;t->NonSecurePL1TimerGSIV=19;t->VirtualTimerGSIV=20;t->NonSecurePL2TimerGSIV=17;
 t->SecurePL1TimerFlags=t->NonSecurePL1TimerFlags=t->VirtualTimerFlags=t->NonSecurePL2TimerFlags=2;
 stamp(t,"GTDT",sizeof(*t),2);
 UINT64 tabs[]={(UINT64)f,(UINT64)m,(UINT64)t};copy(x+36,tabs,24);stamp(x,"XSDT",60,1);
 copy(r,"RSD PTR ",8);copy(r->OemId,"DIEGO ",6);r->Revision=2;r->Length=sizeof(*r);r->XsdtAddress=(UINT64)x;
 r->Checksum=complement(p,20);r->ExtendedChecksum=complement(p,sizeof(*r));
 EFI_GUID id=EFI_ACPI_20_TABLE_GUID;
 return B->InstallConfigurationTable(&id,r);
}
