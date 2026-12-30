param([ValidateSet("winpe","emmc")][string]$Target="winpe",
      [string]$Python="python", [string]$Zig="zig")
$ErrorActionPreference="Stop"
Push-Location $PSScriptRoot
try {
    $env:DIEGO_PYTHON=(Get-Command $Python -CommandType Application | Select-Object -First 1).Source
    $env:DIEGO_ZIG=(Get-Command $Zig -CommandType Application | Select-Object -First 1).Source
    New-Item -ItemType Directory -Force zig-cache | Out-Null
    foreach($file in 'boot-original.img','AAVMF_CODE.no-secboot.fd','MdePkg/Include/Uefi.h') {
        if(!(Test-Path "inputs/$file")) { throw "Missing inputs/$file" }
    }
    if((Get-FileHash inputs/AAVMF_CODE.no-secboot.fd).Hash -ne '5D3147294C56CE8CB636C57C181776A89BC7BA254274C35698DC5795758052D3'){throw 'Unexpected AAVMF build'}
    ./font.ps1
    & $env:DIEGO_PYTHON fv.py
    if($LASTEXITCODE){throw 'FV extraction failed'}
    if($Target -eq 'winpe'){
        & $env:DIEGO_PYTHON fat11.py pe
        if($LASTEXITCODE){throw 'FAT creation failed'}
        & $env:DIEGO_PYTHON stage12.py
        if($LASTEXITCODE){throw 'RAM staging failed'}
        ./build13.ps1
        Get-FileHash stage12.bin,diego-winpe-v13.img
    }else{
        node build-diego.cjs
        if($LASTEXITCODE){throw 'lk2nd input mismatch'}
        ./build6.ps1
        Get-FileHash diego-emmc-v6.img
    }
}finally{Pop-Location}
