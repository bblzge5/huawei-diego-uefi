from pathlib import Path as P
import struct,zlib,hashlib
im=P('diego-winpe-v18.img').read_bytes()
assert im[:8]==b'ANDROID!'
klen,_,rdlen=struct.unpack_from('<III',im,8)
assert rdlen==2048 and len(im)==4096+((klen+2047)&~2047)
dec=zlib.decompressobj(31)
pe=dec.decompress(im[2048:2048+klen])
assert dec.eof and pe==P('pe.bin').read_bytes()
assert dec.unused_data[:4]==bytes.fromhex('d00dfeed')
assert P('board7.efi').read_bytes() in pe
with open('stage18.bin','rb') as f:
 assert f.read(16<<20)==bytes(16<<20)
 fat=f.read()
assert len(fat)==208<<20 and fat==P('win18.fat').read_bytes()
assert hex(zlib.crc32(fat)) in P('crc18.h').read_text()
assert P('Diag18/Media/sources/boot.wim').read_bytes() in fat
print('Stage + WIM + CRC, packaged kernel + board EFI + DTB header OK')
for p in ['stage18.bin','diego-winpe-v18.img']:
 h=hashlib.sha256(P(p).read_bytes()).hexdigest()

 print(p,h)
