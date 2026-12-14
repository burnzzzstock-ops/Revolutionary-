#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $EngineRoot,
    [Parameter(Mandatory)][string] $LockPath,
    [Parameter(Mandatory)][ValidateSet('Surfaces','Foliage')][string] $Job,
    [string] $MeshRoot,
    [string] $ProjectDir=(Join-Path $PSScriptRoot '../..')
)
$ErrorActionPreference='Stop'
$dir=(Resolve-Path -LiteralPath $ProjectDir).Path
$project=(Resolve-Path -LiteralPath "$dir/Revolutionary.uproject").Path
$editor=(Resolve-Path -LiteralPath "$EngineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe").Path
$evidence=New-Item -ItemType Directory -Force "$dir/Saved/Woodland"
$id=$Job+'-'+[guid]::NewGuid().ToString('N')
$log=Join-Path $evidence.FullName ($id+'.log')
$report=Join-Path $evidence.FullName ($id+'.json')
$env:REV_WOOD_JOB=$Job
$env:REV_WOOD_RECEIPT=$report
if ($Job -eq 'Foliage') {
    $env:REV_WOOD_SOURCE=(Resolve-Path -LiteralPath $MeshRoot).Path
    foreach($file in 'Oak','Maple','Pine','Shrub','Grass','Reed','Stone','Greens'){
        if (!(Test-Path -LiteralPath "$MeshRoot/$file.fbx" -PathType Leaf)){throw "Missing $file.fbx"}
    }
}
& "$PSScriptRoot/../../Tools/With-GpuLease.ps1" -LockPath $LockPath -Task {
    $argsList=@(('"' + $project + '"'),('-ExecutePythonScript="'+$PSScriptRoot+'/import_woodland.py"'),
        '-RenderOffscreen','-unattended','-NoSaveConfig','-d3d11','-nop4','-nosplash','-nosound',
        ('-abslog="'+$log+'"'),'-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75')
    $process=Start-Process -FilePath $editor -ArgumentList $argsList -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode -or !(Test-Path -LiteralPath $report) -or
        !(Select-String -LiteralPath $log -SimpleMatch "RV_WOOD_PASS $Job" -Quiet)) {
        throw "Woodland $Job failed. Check $log"
    }
    $result=Get-Content -LiteralPath $report -Raw | ConvertFrom-Json
    foreach($name in $result.objects) {
        if(!(Test-Path -LiteralPath "$dir/Content/Revolutionary/Landscape/Woodland/$name.uasset")) {throw "Missing $name"}
    }
    Write-Output "Verified $($result.objects.Count) $Job objects. $report"
}
