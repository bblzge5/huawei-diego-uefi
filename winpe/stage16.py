from pathlib import Path as P
import zlib
b=P('win16.fat').read_bytes()
assert len(b)==208<<20 and b[:4]==bytes.fromhex('eb589044')
P('crc16.h').write_text('#define DISK_CRC 0x%08xU\n'%zlib.crc32(b))
with open('stage16.bin','wb') as f:
 f.write(bytes(16<<20))
 f.write(b)
