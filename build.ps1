param([ValidateSet("winpe","emmc","diag16","diag17","diag18","diag19","diag20")][string]$Target="winpe",
      [string]$Python="python", [string]$Zig="zig")
$ErrorActionPreference="Stop"
$out = Join-Path $PSScriptRoot 'out'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$names = @{}
foreach ($folder in 'firmware','tools','winpe','tests') {
    foreach ($file in Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot $folder) -File) {
        if ($names.ContainsKey($file.Name)) { throw "Duplicate build input: $($file.Name)" }
        $names[$file.Name] = $true
        Copy-Item -LiteralPath $file.FullName -Destination $out -Force
    }
}
Push-Location $out
try {
    $env:DIEGO_PYTHON=(Get-Command $Python -CommandType Application | Select-Object -First 1).Source
    $env:DIEGO_ZIG=(Get-Command $Zig -CommandType Application | Select-Object -First 1).Source
    New-Item -ItemType Directory -Force zig-cache | Out-Null
    foreach($file in 'boot-original.img','AAVMF_CODE.no-secboot.fd','MdePkg/Include/Uefi.h') {
        if(!(Test-Path "../inputs/$file")) { throw "Missing ../inputs/$file" }
    }
    if((Get-FileHash ../inputs/AAVMF_CODE.no-secboot.fd).Hash -ne '5D3147294C56CE8CB636C57C181776A89BC7BA254274C35698DC5795758052D3'){throw 'Unexpected AAVMF build'}
    ./font.ps1
    & $env:DIEGO_PYTHON fv.py
    if($LASTEXITCODE){throw 'FV extraction failed'}
    if($Target -eq 'diag16'){
        foreach($step in 'diag16.py','fat16.py','stage16.py'){
            if($step -eq 'fat16.py'){ & $env:DIEGO_PYTHON $step pe }
            else { & $env:DIEGO_PYTHON $step }
            if($LASTEXITCODE){throw "Failed $step"}
        }
        ./build16.ps1
        & $env:DIEGO_PYTHON verify16.py
        if($LASTEXITCODE){throw 'v16 verification failed'}
    }elseif($Target -eq 'diag17'){
        foreach($step in 'diag17.py','fat17.py','stage17.py'){
            if($step -eq 'fat17.py'){ & $env:DIEGO_PYTHON $step pe }
            else { & $env:DIEGO_PYTHON $step }
            if($LASTEXITCODE){throw "Failed $step"}
        }
        ./build17.ps1
        & $env:DIEGO_PYTHON verify17.py
        if($LASTEXITCODE){throw 'v17 verification failed'}
    }elseif($Target -eq 'diag18'){
        foreach($step in 'diag18.py','fat18.py','stage18.py'){
            if($step -eq 'fat18.py'){ & $env:DIEGO_PYTHON $step pe }
            else { & $env:DIEGO_PYTHON $step }
            if($LASTEXITCODE){throw "Failed $step"}
        }
        ./build18.ps1
        & $env:DIEGO_PYTHON verify18.py
        if($LASTEXITCODE){throw 'v18 verification failed'}
    }elseif($Target -eq 'diag19'){
        foreach($step in 'diag19.py','fat19.py','stage19.py'){
            if($step -eq 'fat19.py'){ & $env:DIEGO_PYTHON $step pe }
            else { & $env:DIEGO_PYTHON $step }
            if($LASTEXITCODE){throw "Failed $step"}
        }
        ./build19.ps1
        & $env:DIEGO_PYTHON verify19.py
        if($LASTEXITCODE){throw 'v19 verification failed'}
    }elseif($Target -eq 'diag20'){
        foreach($step in 'diag20.py','fat20.py','stage20.py'){
            if($step -eq 'fat20.py'){ & $env:DIEGO_PYTHON $step pe }
            else { & $env:DIEGO_PYTHON $step }
            if($LASTEXITCODE){throw "Failed $step"}
        }
        ./build20.ps1
        & $env:DIEGO_PYTHON verify20.py
        if($LASTEXITCODE){throw 'v20 verification failed'}
    }elseif($Target -eq 'winpe'){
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
