static EFI_BLOCK_IO_MEDIA whole={.MediaId=1,.MediaPresent=1,.ReadOnly=1,.BlockSize=512,.IoAlign=1};
static UINT8 meta[34*512],tail[33*512],hdpath[66];
static EFI_STATUS readwhole(BIO*p,UINT32 id,EFI_LBA l,UINTN n,VOID*v){
 if(id!=1)return EFI_MEDIA_CHANGED;
 if(n%512)return EFI_BAD_BUFFER_SIZE;
 if(!v||l>whole.LastBlock||n/512>whole.LastBlock+1-l)return EFI_INVALID_PARAMETER;
 UINT8*dst=v;
 while(n){
  if(l<34)copy(dst,meta+l*512,512);
  else if(l<2048)B->SetMem(dst,512,0);
  else if(l>whole.LastBlock-33)copy(dst,tail+(l-whole.LastBlock+32)*512,512);
  else copy(dst,disk+(l-2048)*512,512);
  dst+=512;n-=512;l++;
 }
 return OK;
}
static BIO raw={EFI_BLOCK_IO_PROTOCOL_REVISION,&whole,resetmedia,readwhole,noWrite,noFlush};
static EFI_HANDLE parent;
static EFI_STATUS partition(void){
 UINT64 length=media.LastBlock+1,last=2048+length+32;
 whole.LastBlock=last;media.LogicalPartition=TRUE;
 UINT8*e=meta+1024,*h=meta+512;
 EFI_GUID esp={0xc12a7328,0xf81f,0x11d2,{0xba,0x4b,0,0xa0,0xc9,0x3e,0xc9,0x3b}};
 EFI_GUID pid={0x42183953,0x1313,0x4944,{0xa2,0x47,2,8,9,5,3,1}};
 EFI_GUID did={0xe544c48b,0xeea2,0x497a,{0x9a,0x6f,2,8,9,5,3,2}};
 meta[450]=0xee;meta[448]=2;meta[451]=meta[452]=meta[453]=255;meta[454]=1;copy(meta+458,&last,4);
 meta[510]=85;meta[511]=170;
 copy(e,&esp,16);copy(e+16,&pid,16);*(UINT64*)(e+32)=2048;*(UINT64*)(e+40)=last-33;copy(e+56,L"WINPE",10);
 copy(h,"EFI PART",8);h[10]=1;h[12]=92;h[24]=1;copy(h+32,&last,8);h[40]=34;*(UINT64*)(h+48)=last-33;
 copy(h+56,&did,16);h[72]=2;h[80]=128;h[84]=128;
 B->CalculateCrc32(e,16384,(UINT32*)(h+88));B->CalculateCrc32(h,92,(UINT32*)(h+16));
 copy(tail,e,16384);UINT8*b=tail+16384;copy(b,h,92);*(UINT32*)(b+16)=0;
 *(UINT64*)(b+24)=last;*(UINT64*)(b+32)=1;*(UINT64*)(b+72)=last-32;B->CalculateCrc32(b,92,(UINT32*)(b+16));
 copy(hdpath,path0,20);UINT8*q=hdpath+20;q[0]=4;q[1]=1;q[2]=42;q[4]=1;q[9]=8;copy(q+16,&length,8);copy(q+24,&pid,16);q[40]=q[41]=2;copy(q+42,path0+20,4);
 return B->InstallMultipleProtocolInterfaces(&parent,&dp,path0,&bg,&raw,NULL);
}
