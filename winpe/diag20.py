from pathlib import Path as P
import ctypes as c,shutil,subprocess as sp
if not __debug__:raise RuntimeError('Do not use optimized Python')
o=c.WinDLL('offreg.dll')
def run(name,*args):
 r=getattr(o,'OR'+name)(*args)
 if r:raise OSError(name,r)
def hive(path):
 h=c.c_void_p();run('OpenHive',str(P(path).resolve()),c.byref(h));return h
def key(h,path,create=False):
 k=c.c_void_p()
 if create:run('CreateKey',h,path,None,0,None,c.byref(k),c.byref(c.c_uint()))
 else:run('OpenKey',h,path,c.byref(k))
 return k
def val(k,n):
 d=c.c_uint();t=c.c_uint();s=c.c_uint(4)
 run('GetValue',k,None,n,c.byref(t),c.byref(d),c.byref(s));assert t.value==4
 return d.value
def policy(h,write=False):
 k=key(h,'Select');i=val(k,'Default');assert i==val(k,'Current')==1;run('CloseKey',k)
 for path,n,v in [(r'partmgr\Parameters','SanPolicy',3),('mountmgr','NoAutoMount',1)]:
  k=key(h,'ControlSet001\\Services\\'+path,write)
  if write:run('SetValue',k,n,4,c.byref(c.c_uint(v)),4)
  assert val(k,n)==v;print(n,v);run('CloseKey',k)
p=P('Diag20');p.mkdir(exist_ok=True)
tool='../inputs/wimtools/wimlib-imagex.exe'
shutil.copytree('../inputs/Media',p/'Media')
w=str(p/'Media/sources/boot.wim')
sp.run([tool,'extract',w,'1','/Windows/System32/config/SYSTEM','--dest-dir=Diag20/original','--no-acls','--no-attributes'],check=True,stdout=sp.DEVNULL)
h=hive(p/'original/SYSTEM');policy(h,True)
if (p/'SYSTEM').exists():raise FileExistsError('Move previous Diag20 output before rebuilding')
run('SaveHive',h,str((p/'SYSTEM').resolve()),6,1);run('CloseHive',h)
def script(name,txt):(p/name).write_bytes(txt.replace('\n','\r\n').encode('ascii'))
script('startnet.cmd',r"""@echo off
echo Diego v20 - eMMC handoff
wpeinit
set seen20=
set K=HKLM\SYSTEM\CurrentControlSet\Enum
pnputil /enum-devices /class SDHost > X:\host.txt 2>&1
pnputil /enum-devices /class DiskDrive > X:\drives.txt 2>&1
diskpart /s X:\Windows\System32\probe.txt > X:\dp.txt 2>&1
cls
echo Diego v20 - eMMC - firmware tag
for /f "tokens=7 delims=\\" %%A in ('reg query %K%\ACPI\DGO0020 2^>nul') do (echo TAG %%A& set seen20=1)
if not defined seen20 reg query %K%\ACPI\DGO0020
echo T test H control V version B before A sample X caps1 K caps0 P/L power
reg query %K%\ACPI\PNP0D40 >nul 2>&1
echo PNP0D40 query (0=present): %errorlevel%
find "Status:" < X:\host.txt
find "Problem Code:" < X:\host.txt
find "Driver Name:" < X:\host.txt
if errorlevel 1 type X:\host.txt
reg query %K%\SD >nul 2>&1
echo SD query (0=present): %errorlevel%
find "Instance ID:" < X:\drives.txt
type X:\dp.txt
echo End of storage probe v20
""")
script('probe.txt','san\nlist disk\nexit\n')
def wim(cmd,*args,**kw):sp.run([tool,cmd,w,*args],check=True,**kw)
wim('update','1','--rebuild',input=b'add Diag20/SYSTEM /Windows/System32/config/SYSTEM\nadd Diag20/startnet.cmd /Windows/System32/startnet.cmd\nadd Diag20/probe.txt /Windows/System32/probe.txt\n',stdout=sp.DEVNULL)
wim('verify',stdout=sp.DEVNULL)
wim('extract','1','/Windows/System32/config/SYSTEM','--dest-dir=Diag20/check','--no-acls','--no-attributes')
h=hive(p/'check/SYSTEM');policy(h);run('CloseHive',h)
