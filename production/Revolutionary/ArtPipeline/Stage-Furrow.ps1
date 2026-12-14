#requires -Version 7.0
param([Parameter(Mandatory)][string]$EngineRoot,[Parameter(Mandatory)][string]$LockPath)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/..").Path
$editor=(Resolve-Path "$EngineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe").Path
$file=Join-Path $root 'Content/Revolutionary/Landscape/M_RV_Furrow.uasset'
if(Test-Path $file){throw 'Furrow material already exists.'}
$log=Join-Path (New-Item -Type Directory -Force "$root/Saved/Logs").FullName ("Furrow-"+[guid]::NewGuid()+".log")
& "$root/Tools/With-GpuLease.ps1" -LockPath $LockPath -Task {
    & $editor "$root/Revolutionary.uproject" "-ExecutePythonScript=$PSScriptRoot/furrow.py" -RenderOffscreen -unattended -NoSaveConfig -d3d11 -nop4 -nosplash -nosound "-abslog=$log" "-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75"
    if($LASTEXITCODE -or !(Test-Path $file) -or !(Select-String -LiteralPath $log -SimpleMatch REVOLUTIONARY_FURROW_READY -Quiet)){ throw "Furrow material failed. Check $log" }
    Write-Output "Verified $file"
}
