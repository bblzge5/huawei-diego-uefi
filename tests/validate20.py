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
   assert (b'PNP0D40' in dev)==(scenario in ('normal','ignored'))
   tag=dev.split(b'DGO0020\0\x08_UID\x0d')[1].split(b'\0')[0]
   print('Firmware tag',tag)
   expected={'normal':'R1S0302F2W1T1','ignored':'R1S0302F2W1T2','unsafe':'R0S0302F2W1T3',
             'error':'R0S0301F2W2T0','timeout':'R0S0301F2W3T0',
             'early':'R0S0301F1W2T0','bad':'R0S0203F1W1T0'}
   tried=scenario in ('normal','ignored','unsafe')
   assert trials==([192] if tried else [])
   assert uc.mem_read(regs+0x28,1)[0]==(192 if scenario=='normal' else 0)
   gpt=scenario not in ('bad','early')
   after={'normal':'01FB0000','ignored':'01F80000','unsafe':'01F80001'}.get(scenario,'00000000')
   tail=('HC0P0V4202' if tried else 'H00P0V0000')+('B01F80000' if gpt else 'B00000000')
   tail+='A'+after+('X12345678' if tried else 'X00000000')+('K342DC8B2' if gpt else 'K00000000')+'L0'
   assert tag==(expected[scenario]+tail).encode(),tag
   assert len(dev)<=512
   assert (dev[37]&15)+16*dev[38]==len(dev)-37
   if scenario in ('normal','ignored'):
    host=dev.index(b'SDH1')
    assert dev[host-4:host]==bytes([91,130,77,4])
    assert len(dev)-host+2==77
    assert dev.endswith(bytes([91,130,17])+b'EMMC\x08_ADR\x00\x08_RMV\x00')
   else:assert b'EMMC' not in dev
   assert int.from_bytes(uc.mem_read(0x07824078,4),'little')==0x41
   assert b'\x5b\x82\x48\x05DG20' in dev
   print('SD node check OK',scenario)
   checktab(m,b'APIC')
   checktab(t,b'GTDT')
   raise SystemExit(0)
  pos=buf.find(b'RSD PTR ',pos+8)
raise AssertionError('no ACPI')

