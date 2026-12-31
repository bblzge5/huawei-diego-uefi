# FAT32 superfloppy, 512 byte clusters, only local WinPE and diagnostic files.
from pathlib import Path as P
import struct,sys
def w(buf,i,fmt,*a):struct.pack_into('<'+fmt,buf,i,*a)
small='manager' in sys.argv or 'mini' in sys.argv
real='pe' in sys.argv or small
media=P('Diag17/Media')
total=425984 if real and not small else 73728
fat=total//128
start=32+2*fat
img=bytearray(total*512)
img[:11]=b'\xeb\x58\x90DIEGO   '
w(img,11,'HBHBHHBHHHII',512,1,32,2,0,0,248,0,63,255,0,total)
w(img,36,'IHHIHH',fat,0,0,2,1,6)
w(img,28,'I',2048)
img[64]=128;img[66]=41
w(img,67,'I',0x4449474f)
img[71:90]=b'DIEGOWINPE FAT32   '
img[510:512]=b'\x55\xaa'
w(img,512,'I',0x41615252);w(img,512+484,'III',0x61417272,0xffffffff,0xffffffff);img[1022:1024]=b'\x55\xaa'
img[3072:4096]=img[:1024]
cursor=2
w(img,32*512,'II',0xffffff8,0xffffffff)
def reserve(n):
 global cursor
 a=cursor;cursor+=n
 assert start+cursor-2<=total
 for k in range(a,cursor):w(img,32*512+4*k,'I',k+1 if k<cursor-1 else 0xfffffff)
 return a
def offset(k):return 512*(start+k-2)
def entry(short,attr,k,n):
 b=bytearray(32);b[:11]=short.encode().ljust(11)
 b[11]=attr;w(b,20,'H',k>>16);w(b,24,'HHI',0x5c21,k&65535,n)
 return b
def adddir(tree,parent):
 a=reserve(8)
 b=entry('.',16,a,0)+entry('..',16,parent if parent!=2 else 0,0) if parent else entry('DIEGOWINPE',8,0,0)
 for name,obj in tree.items():
  parts=name.upper().split('.');long=len(parts[0])>8 or len(parts[-1])>3 and len(parts)>1
  short=(parts[0][:6]+'~1' if long else parts[0]).ljust(8)+(parts[1] if len(parts)>1 else '').ljust(3)
  if long:
   assert len(name)<13
   c=0
   for ch in short.encode():c=(((c&1)<<7)+(c>>1)+ch)&255
   lfn=bytearray(32);lfn[0]=65;lfn[11]=15;lfn[13]=c
   txt=(name+'\0').ljust(13,'\uffff').encode('utf-16-le')
   lfn[1:11]=txt[:10];lfn[14:26]=txt[10:22];lfn[28:32]=txt[22:];b+=lfn
  if isinstance(obj,dict):b+=entry(short,16,adddir(obj,a),0)
  else:
   data=obj.read_bytes();k=reserve((len(data)+511)//512)
   img[offset(k):offset(k)+len(data)]=data;b+=entry(short,0x20,k,len(data))
 assert len(b)<=4096;img[offset(a):offset(a)+len(b)]=b
 return a
efi=media/'EFI/Boot/bootaa64.efi' if real else P('../inputs/check.efi')
data=efi.read_bytes();pe=struct.unpack_from('<I',data,60)[0];assert data[pe:pe+6]==b'PE\0\0\x64\xaa'
tree={'EFI':{'BOOT':{'BOOTAA64.EFI':efi}}}
if real:
 tree['EFI']['Microsoft']={'BOOT':{'BCD':media/'EFI/Microsoft/Boot/BCD'}}
 if 'mini' not in sys.argv:tree['BOOT']={'BOOT.SDI':media/'Boot/boot.sdi'}
 if not small:tree['SOURCES']={'BOOT.WIM':media/'sources/boot.wim'}
assert adddir(tree,0)==2
img[(32+fat)*512:start*512]=img[16384:(32+fat)*512]
assert len(img)==total*512
P('win17.fat').write_bytes(img)
if 'mini' in sys.argv:
 assert not any(img[0x280000:])
 P('mini.bin').write_bytes(img[:0x280000])
print('sectors',total,'used',cursor-2)



