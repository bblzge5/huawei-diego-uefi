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
p=P('Diag16');p.mkdir(exist_ok=True)
tool='../inputs/wimtools/wimlib-imagex.exe'
shutil.copytree('../inputs/Media',p/'Media')
w=str(p/'Media/sources/boot.wim')
sp.run([tool,'extract',w,'1','/Windows/System32/config/SYSTEM','--dest-dir=Diag16/original','--no-acls','--no-attributes'],check=True,stdout=sp.DEVNULL)
h=hive(p/'original/SYSTEM');policy(h,True)
if (p/'SYSTEM').exists():raise FileExistsError('Move previous Diag16 output before rebuilding')
run('SaveHive',h,str((p/'SYSTEM').resolve()),6,1);run('CloseHive',h)
def script(name,txt):(p/name).write_bytes(txt.replace('\n','\r\n').encode('ascii'))
script('startnet.cmd',r"""@echo off
echo Diego v16 - SDCC1 clocks
wpeinit
set D=X:\Windows\System32
set K=HKLM\SYSTEM\CurrentControlSet\Enum
pnputil /enum-devices /class SDHost > X:\first.txt 2>&1
reg query %K%\ACPI\PNP0D40\1 /v Service > X:\service.txt 2>&1
reg query %K%\ACPI\PNP0D40\1\LogConf /v BootConfig > X:\resources.txt 2>&1
wevtutil qe Microsoft-Windows-Kernel-PnP/Configuration /q:"*[System[EventID=411] and EventData[Data[@Name='DeviceInstanceId']='ACPI\PNP0D40\1']]" /c:1 /rd:true /f:text > X:\event.txt 2>&1
set E=%errorlevel%
cls
echo Diego v16 - page 1 - startup
find "Status:" < X:\first.txt
type X:\service.txt
type X:\resources.txt
echo Event 411 query rc=%E%
for %%G in (X:\event.txt) do if %%~zG==0 echo No event text
type X:\event.txt
echo Page 2 follows automatically
ping -n 19 127.0.0.1 >nul
pnputil /enum-devices /class SDHost > X:\second.txt 2>&1
pnputil /enum-devices /class DiskDrive > X:\disk.txt 2>&1
cls
echo Diego v16 - page 2 - eMMC
echo SDHost:
find "Instance ID:" < X:\second.txt
find "Status:" < X:\second.txt
find "Problem Code:" < X:\second.txt
find "Driver Name:" < X:\second.txt
if errorlevel 1 type X:\second.txt
echo SD children:
reg query %K%\SD 2>&1
echo DiskDrive:
type X:\disk.txt
diskpart /s %D%\probe.txt
echo End of storage probe v16
""")
script('probe.txt','san\nlist disk\nexit\n')

w=str(p/'Media/sources/boot.wim')
def wim(cmd,*args,**kw):sp.run([tool,cmd,w,*args],check=True,**kw)
wim('update','1','--rebuild',input=b'add Diag16/SYSTEM /Windows/System32/config/SYSTEM\nadd Diag16/startnet.cmd /Windows/System32/startnet.cmd\nadd Diag16/probe.txt /Windows/System32/probe.txt\n',stdout=sp.DEVNULL)
wim('verify',stdout=sp.DEVNULL)
wim('extract','1','/Windows/System32/config/SYSTEM','--dest-dir=Diag16/check','--no-acls','--no-attributes')
h=hive(p/'check/SYSTEM');policy(h);run('CloseHive',h)
