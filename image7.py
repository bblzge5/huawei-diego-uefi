from fv import *
import struct
def pack(fmt,*args):return struct.pack('<'+fmt,*args)
def G(s):return uuid.UUID(s).bytes_le
def align(s,a=8,val=b'\0'):return s+val*((-len(s))%a)
def hob(t,data):return pack('HHI',t,len(data)+8,0)+data
def alloc(addr,size,typ,owner=bytes(16),extra=b''):return hob(2,owner+pack('QQII',addr,size,typ,0)+extra)
def sect(t,s):return pack('I',len(s)+4+(t<<24))+s
def ffs(g,t,s):
 h=G(g)+bytes([0,0,t,0])+pack('I',len(s)+24)
 return h[:16]+bytes([-sum(h)%256,0xaa])+h[18:23]+b'\xf8'+s
def driver(pe):return ffs('e6175633-0433-4ded-bb2e-bba2276cd808',7,align(sect(19,b'\x06\x08'),4)+sect(16,pe))
def volume(files):
 h=bytearray(P('main.fv').read_bytes()[:72]);h[:16]=bytes(16)
 size=0x300000
 struct.pack_into('<Q',h,32,size);struct.pack_into('<HHHII',h,50,0,0,512,size//4096,4096)
 struct.pack_into('<H',h,50,-sum(struct.unpack('<36H',h))%65536)
 body=b''.join(align(f,8,b'\xff') for f in files)
 assert len(body)+72<=size
 return bytes(h)+(body+b'\xff'*(size-72-len(body)))
def relocate(pe,base):
 pe=bytearray(pe);o=u(pe,60)+24
 assert u(pe,o+24,8)==0 and len(pe)==u(pe,o+56)
 i=u(pe,o+152);end=i+u(pe,o+156)
 while i<end and u(pe,i+4):
  n=u(pe,i+4)
  for k in range(i+8,i+n,2):
   v=u(pe,k,2)
   if not v:continue
   assert v>>12==10
   pos=u(pe,i)+(v&4095);struct.pack_into('<Q',pe,pos,base+u(pe,pos,8))
  i+=n
 struct.pack_into('<Q',pe,o+24,base)
 return bytes(pe),base+u(pe,o+16)
base=0xa1000000;top=0xa9000000;core=0xa8000000;fvbase=0xa8100000;shell=0xa8500000
def build():
 m=modules()
 pe,entry=relocate(dict(sections(m['DxeCore']))[16],core)
 files=[m['DxeCore'],m['DevicePathDxe']]
 if P('board7.efi').exists():files.append(driver(P('board7.efi').read_bytes()))
 files.extend(m[k] for k in ['RuntimeDxe','SecurityStubDxe','HiiDatabase','EnglishDxe','DiskIoDxe','Fat'])
 files.insert(0,ffs('fc510ee7-ffdc-11d4-bd41-0080c73c8881',2,sect(25,b''.join(f[:16] for f in files[1:]))))
 files.append(m['Shell'])
 vol=volume(files)
 app=P('font.bin').read_bytes()
 h=hob(3,bytes(16)+pack('IIQQ',0,0x3c07,base,top-base))+hob(6,bytes([36,16])+bytes(6))
 h+=hob(3,bytes(16)+pack("IIQQ",0,0x3c07,0x60000000,0x20000000))
 h+=alloc(core,len(pe),3,G('f8e21975-0899-4f58-a4be-5525a9c6d77a'),m['DxeCore'][:16]+pack('Q',entry))
 h+=alloc(top-0x100000,0x100000,4,G('4ed4bf27-4092-42e9-807d-527b1d00c9bd'))
 h+=alloc(fvbase,len(vol),4)+hob(5,pack('QQ',fvbase,len(vol)))+alloc(shell,0x200000,4)
 h=hob(1,pack('IIQQQQQ',9,0,core,base,core,base+56+len(h)+8,base+56+len(h)))+h+hob(65535,b'')
 for k,v in [('hob',h),('core',pe),('volume',vol),('font',app)]:P(k+'.bin').write_bytes(v)
 return entry,[(base,h),(core,pe),(fvbase,vol),(0xa8600000,app)]
if __name__=='__main__':print(hex(build()[0]))
