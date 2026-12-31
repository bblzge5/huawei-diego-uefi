import lzma,struct,uuid,pathlib
P=pathlib.Path
def guid(b):return str(uuid.UUID(bytes_le=b[:16]))
def u(b,i,n=4):return int.from_bytes(b[i:i+n],'little')
def fv(b):
 p=(u(b,48,2)+7)&~7
 while p+24<len(b) and b[p+18]!=255:
  n=u(b,p+20,3)
  if n<24:break
  f=b[p:p+n];p+=(n+7)&~7
  yield f
def sections(f):
 p=24
 while p+4<=len(f):
  n=u(f,p,3)
  if n<4:break
  yield f[p+3],f[p+4:p+n]
  p+=(n+3)&~3
if __name__=='__main__':
 b=P('../inputs/AAVMF_CODE.no-secboot.fd').read_bytes()
 b=b[b.index(b'_FVH')-40:]
 print(b[:80].hex())
 for f in fv(b):
  print(guid(f),f[18],len(f),[t for t,s in sections(f)])
  for t,s in sections(f):
   if t==2:
    d=lzma.decompress(s[u(s,16,2)-4:])
    print(len(d),d[:100].hex())
    P('main.fv').write_bytes(d[d.index(b'_FVH')-40:])

def name(f):
 return next((s.decode('utf-16le').rstrip(chr(0)) for t,s in sections(f) if t==21),guid(f))
def modules():
 return {name(f):f for f in fv(P('main.fv').read_bytes()) if f[18]!=240}
if __name__=='__main__':
 for k,f in modules().items():print(k,len(f),[t for t,s in sections(f)] if k in ('DxeCore','PcdDxe') else '')
