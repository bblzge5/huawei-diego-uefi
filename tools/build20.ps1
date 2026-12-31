./timestamp.ps1
$env:ZIG_GLOBAL_CACHE_DIR=(Resolve-Path zig-cache).Path
$z=$env:DIEGO_ZIG
& $z cc -target aarch64-windows-gnu -nostdinc -ffreestanding -fno-stack-protector -Os -fshort-wchar -I../inputs/MdePkg/Include -I../inputs/MdePkg/Include/AArch64 -c board20.c -o board7.obj
if($LASTEXITCODE){throw 'compile'}
& $z lld-link /timestamp:0 /entry:EfiMain /machine:arm64 /subsystem:efi_boot_service_driver /nodefaultlib /out:board7.efi board7.obj
if($LASTEXITCODE){throw 'link'}

$env:ZIG_GLOBAL_CACHE_DIR=(Resolve-Path zig-cache).Path
$z=$env:DIEGO_ZIG
& $env:DIEGO_PYTHON image7.py
if($LASTEXITCODE){throw 'build FV'}
$tag=(Get-FileHash volume.bin).Hash
& $z cc -target aarch64-freestanding -Os -nostdinc -ffreestanding "-DFV_$tag" "-DROM_$((Get-FileHash import12.inc).Hash)" -c start14.S -o start.o
if($LASTEXITCODE){throw 'asm'}
& $z ld.lld -Ttext=0 -e _start --oformat=binary start.o -o pe.bin
if($LASTEXITCODE){throw 'link'}
node pack20.cjs
if($LASTEXITCODE){throw 'package'}
