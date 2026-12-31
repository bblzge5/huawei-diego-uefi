from pathlib import Path as P
import struct,zlib,hashlib
im=P('diego-winpe-v19.img').read_bytes()
assert '#include "winram19.h"' in P('board19.c').read_text()
assert '#include "crc19.h"' in P('winram19.h').read_text()
assert im[:8]==b'ANDROID!'
klen,_,rdlen=struct.unpack_from('<III',im,8)
assert rdlen==2048 and len(im)==4096+((klen+2047)&~2047)
dec=zlib.decompressobj(31)
pe=dec.decompress(im[2048:2048+klen])
assert dec.eof and pe==P('pe.bin').read_bytes()
assert dec.unused_data[:4]==bytes.fromhex('d00dfeed')
assert P('board7.efi').read_bytes() in pe
with open('stage19.bin','rb') as f:
 assert f.read(16<<20)==bytes(16<<20)
 fat=f.read()
assert len(fat)==208<<20 and fat==P('win19.fat').read_bytes()
assert hex(zlib.crc32(fat)) in P('crc19.h').read_text()
assert P('Diag19/Media/sources/boot.wim').read_bytes() in fat
print('Stage + WIM + CRC, packaged kernel + board EFI + DTB header OK')
for p in ['stage19.bin','diego-winpe-v19.img']:
 h=hashlib.sha256(P(p).read_bytes()).hexdigest()

 print(p,h)
