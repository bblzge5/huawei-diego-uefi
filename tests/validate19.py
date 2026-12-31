# Verify the actual ACPI tables in the emulated guest after DXE dispatch.
def read(a,n):return bytes(uc.mem_read(a,n))
def checktab(a,sig):
 h=read(a,36)
 assert h[:4]==sig
 data=read(a,int.from_bytes(h[4:8],'little'))
 assert sum(data)%256==0
 print(sig,len(data),'OK')
 return data
for lo,n in [(base,top-base),(0x7f000000,0x1000000)]:
 buf=read(lo,n)
 pos=buf.find(b'RSD PTR ')
 while pos!=-1:
  r=buf[pos:pos+36]
  if r[9:15]==b'DIEGO ' and r[15]==2 and (pos+lo)%4096==0:
   assert sum(r[:20])%256==sum(r)%256==0
   x=checktab(struct.unpack_from('<Q',r,24)[0],b'XSDT')
   f,m,t=struct.unpack_from('<QQQ',x,36)
   ds=checktab(f,b'FACP')
   assert checktab(struct.unpack_from('<Q',ds,140)[0],b'DSDT').count(b'ACPI0007')==8
   dev=checktab(struct.unpack_from('<Q',ds,140)[0],b'DSDT')
   assert (b'PNP0D40' in dev)==(scenario=='normal')
   tag=dev.split(b'DGO0019\0\x08_UID\x0d')[1].split(b'\0')[0]
   print('Firmware tag',tag)
   expected={'normal':b'R1S0302F2W1I00000001','error':b'R0S0301F2W2I00018001',
             'early':b'R0S0301F1W2I00018000','timeout':b'R0S0301F2W3I00000000',
             'bad':b'R0S0203F1W1I00000001'}
   tail=b'G00000000E00000000K00000000' if scenario in ('bad','early') else b'G01F80000E01F80000K342DC8B2'
   assert tag==expected[scenario]+b'C0087B01F80000'+tail,tag
   assert len(dev)<=512
   assert (dev[37]&15)+16*dev[38]==len(dev)-37
   if scenario=='normal':
    host=dev.index(b'SDH1')
    assert dev[host-4:host]==bytes([91,130,77,4])
    assert len(dev)-host+2==77
    assert dev.endswith(bytes([91,130,17])+b'EMMC\x08_ADR\x00\x08_RMV\x00')
   else:assert b'EMMC' not in dev
   assert int.from_bytes(uc.mem_read(0x07824078,4),'little')==0x41
   assert b'\x5b\x82\x48\x05DG19' in dev
   print('SD node check OK',scenario)
   checktab(m,b'APIC')
   checktab(t,b'GTDT')
   raise SystemExit(0)
  pos=buf.find(b'RSD PTR ',pos+8)
raise AssertionError('no ACPI')

