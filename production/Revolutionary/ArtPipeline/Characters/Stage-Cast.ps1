#requires -Version 7
[CmdletBinding(SupportsShouldProcess)]
param(
    [Parameter(Mandatory)][string]$Kit,
    [ValidateSet("Check","Import","Smoke")][string]$Action="Check",
    [string]$EngineRoot,
    [string]$LockPath,
    [string]$Python="python"
)
$ErrorActionPreference="Stop"
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$source=(Resolve-Path -LiteralPath $Kit).Path
$checker="$PSScriptRoot/rig_contract.py"
& $Python -B $checker $source
if($LASTEXITCODE){throw "Cast source validation failed"}
if($Action -eq "Check"){return}
if(!$PSCmdlet.ShouldProcess("/Game/Revolutionary/Characters/AlderBrook", "$Action original character set")){return}
if(!$EngineRoot -or !$LockPath){throw "Supply EngineRoot and the shared GPU LockPath"}
$editor=(Resolve-Path "$EngineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe").Path
$build=Get-Content "$EngineRoot/Engine/Build/Build.version" -Raw | ConvertFrom-Json
if($build.MajorVersion -ne 5 -or $build.MinorVersion -ne 9){throw "UE 5.9 required"}
$uproject=(Resolve-Path "$root/Revolutionary.uproject").Path
$lock=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($LockPath)
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Cast").FullName
$id=[guid]::NewGuid().ToString("N")
$log=Join-Path $dir "$id.log"
& "$root/Tools/With-GpuLease.ps1" -LockPath $lock -Task {
    if($Action -eq "Smoke"){
        & $editor $uproject -game -VillageCastSmoke -NullRHI -unattended -nop4 -nosplash -nosound "-abslog=$log"
        if($LASTEXITCODE -or !(Test-Path $log) -or !(Select-String -SimpleMatch "REVOLUTIONARY_CAST_PASS" -Path $log -Quiet)){
            throw "Skeletal component smoke failed or lacked the success marker. Inspect $log"
        }
        Write-Output "PASS skeletal component smoke | $log"
        return
    }
    $target="$root/Content/Revolutionary/Characters/AlderBrook"
    if((Test-Path $target) -and @(Get-ChildItem -LiteralPath $target -Force).Count){throw "Target already populated. Use a fresh project copy."}
    $plan=Join-Path $dir "$id.json"
    $receipt=Join-Path $dir "$id.receipt.json"
    & $Python -B $checker $source --plan $plan | Out-Null
    if($LASTEXITCODE){throw "Cannot prepare checked import plan"}
    $prior=$env:RV_CAST_PLAN
    try {
        $env:RV_CAST_PLAN=$plan
        & $editor $uproject "-ExecutePythonScript=$PSScriptRoot/import_cast.py" -unattended -nop4 -nosplash -nosound -NoSaveConfig -RenderOffscreen -d3d11 "-abslog=$log" "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False" "-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75"
        if($LASTEXITCODE -or !(Test-Path $receipt) -or !(Test-Path $log) -or !(Select-String -SimpleMatch "REVOLUTIONARY_CAST_IMPORTED" -Path $log -Quiet)){
            throw "Editor import failed or left no fresh receipt. Inspect $log"
        }
    } finally { $env:RV_CAST_PLAN=$prior }
    $result=Get-Content $receipt -Raw | ConvertFrom-Json -AsHashtable
    $expected=Get-Content $plan -Raw | ConvertFrom-Json -AsHashtable
    if($result.assets.Count -ne 11 -or $result.bones -ne 22 -or $result.lod_count -ne 2){throw "Unexpected imported cast"}
    foreach($name in $expected.files.Keys){
        if($result.files[$name].sha256 -cne $expected.files[$name].sha256){throw "Receipt mismatch $name"}
    }
    Write-Output "Imported cast | $receipt"
}
