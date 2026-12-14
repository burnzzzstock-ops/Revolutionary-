#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $EngineRoot,
    [Parameter(Mandatory)][string] $LockPath,
    [Parameter(Mandatory)][string] $MeshRoot,
    [ValidateSet('Import','Verify')][string] $Action='Import',
    [string] $ProjectDir=(Join-Path $PSScriptRoot '../..'),
    [string] $Python='python'
)
$ErrorActionPreference='Stop'
$dir=(Resolve-Path -LiteralPath $ProjectDir).Path
$project=(Resolve-Path -LiteralPath "$dir/Revolutionary.uproject").Path
$editor=(Resolve-Path -LiteralPath "$EngineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe").Path
$source=(Resolve-Path -LiteralPath $MeshRoot).Path
$check="$PSScriptRoot/check_export.py"
& $Python -B $check --meshes $source
if ($LASTEXITCODE) { throw "Timber yard input check failed" }
$evidence=New-Item -ItemType Directory -Force -Path (Join-Path $dir 'Saved/TimberYard')
$id=$Action+'-'+[guid]::NewGuid().ToString('N')
$log=Join-Path $evidence.FullName ($id+'.log')
$report=Join-Path $evidence.FullName ($id+'.json')
$priorSource=$env:REV_TIMBER_SOURCE
$priorReceipt=$env:REV_TIMBER_RECEIPT
$priorAction=$env:REV_TIMBER_ACTION
try {
    $env:REV_TIMBER_SOURCE=$source
    $env:REV_TIMBER_RECEIPT=$report
    $env:REV_TIMBER_ACTION=$Action
    & "$PSScriptRoot/../../Tools/With-GpuLease.ps1" -LockPath $LockPath -Task {
        $argsList=@(('"'+$project+'"'),('-ExecutePythonScript="'+$PSScriptRoot+'/import_yard.py"'),
            '-RenderOffscreen','-unattended','-NoSaveConfig','-d3d11','-nop4','-nosplash','-nosound',
            '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False',('-abslog="'+$log+'"'),
            '-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75')
        $process=Start-Process -FilePath $editor -ArgumentList $argsList -WindowStyle Hidden -Wait -PassThru
        if($process.ExitCode -or !(Test-Path -LiteralPath $report) -or
            !(Select-String -LiteralPath $log -SimpleMatch "RV_TIMBER_YARD_PASS $Action" -Quiet)) {
            throw "Timber yard $Action failed. Check $log"
        }
        & $Python -B $check --meshes $source --receipt $report
        if ($LASTEXITCODE) { throw "Timber yard receipt mismatch" }
        $result=Get-Content -LiteralPath $report -Raw | ConvertFrom-Json
        if($result.action -cne $Action) { throw "Timber yard action mismatch" }
        foreach($name in $result.objects) {
            $hash=Get-FileHash -LiteralPath "$dir/Content/Revolutionary/TimberYard/$name.uasset" -Algorithm SHA256
            if($hash.Hash -ne $result.packages.$name) { throw "Package mismatch $name" }
        }
        Write-Output "Verified timber yard $Action. $report"
    }
} finally {
    $env:REV_TIMBER_SOURCE=$priorSource
    $env:REV_TIMBER_RECEIPT=$priorReceipt
    $env:REV_TIMBER_ACTION=$priorAction
}
