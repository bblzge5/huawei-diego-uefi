 rdstart=a;rdend=z;
 if(a!=0x43600000||*(UINT32*)a!=0x449058eb)return EFI_BAD_BUFFER_SIZE;
 
 z=a+(208ULL<<20);
 source=a;
 UINT32 crc=0;
 out(NULL,L"Checking 208 MiB RAM disk...\r\n");
 if(B->CalculateCrc32((VOID*)a,z-a,&crc)||crc!=DISK_CRC)return EFI_CRC_ERROR;
 out(NULL,L"WinPE disk CRC OK\r\n");
