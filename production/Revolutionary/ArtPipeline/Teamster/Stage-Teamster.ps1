#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string] $EngineRoot,
    [Parameter(Mandatory)][string] $LockPath,
    [Parameter(Mandatory)][string] $MeshRoot,
    [string] $ProjectDir=(Join-Path $PSScriptRoot '../..')
)
$ErrorActionPreference='Stop'
$dir=(Resolve-Path -LiteralPath $ProjectDir).Path
$project=(Resolve-Path -LiteralPath "$dir/Revolutionary.uproject").Path
$editor=(Resolve-Path -LiteralPath "$EngineRoot/Engine/Binaries/Win64/UnrealEditor-Cmd.exe").Path
$source=(Resolve-Path -LiteralPath $MeshRoot).Path
foreach($name in 'SM_RV_Teamster.fbx','manifest.json') {
    if(!(Test-Path -LiteralPath (Join-Path $source $name) -PathType Leaf)){throw "Missing $name"}
}
$evidence=New-Item -ItemType Directory -Force -Path (Join-Path $dir 'Saved/Teamster')
$id='Teamster-'+[guid]::NewGuid().ToString('N')
$log=Join-Path $evidence.FullName ($id+'.log')
$report=Join-Path $evidence.FullName ($id+'.json')
$priorSource=$env:REV_TEAMSTER_SOURCE
$priorReceipt=$env:REV_TEAMSTER_RECEIPT
try {
    $env:REV_TEAMSTER_SOURCE=$source
    $env:REV_TEAMSTER_RECEIPT=$report
    & "$PSScriptRoot/../../Tools/With-GpuLease.ps1" -LockPath $LockPath -Task {
        $argsList=@(('"'+$project+'"'),('-ExecutePythonScript="'+$PSScriptRoot+'/import_teamster.py"'),
            '-RenderOffscreen','-unattended','-NoSaveConfig','-d3d11','-nop4','-nosplash','-nosound',
            '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False',('-abslog="'+$log+'"'),
            '-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75')
        $process=Start-Process -FilePath $editor -ArgumentList $argsList -WindowStyle Hidden -Wait -PassThru
        if($process.ExitCode -or !(Test-Path -LiteralPath $report) -or
            !(Select-String -LiteralPath $log -SimpleMatch 'REVOLUTIONARY_TEAMSTER_IMPORTED' -Quiet)) {
            throw "Teamster import failed. Check $log"
        }
        $result=Get-Content -LiteralPath $report -Raw | ConvertFrom-Json
        if($result.schema -ne 'revolutionary.teamster.import.1' -or $result.destination -ne '/Game/Revolutionary/Characters/Teamster' -or
            $result.objects.Count -ne 2 -or 'M_RV_Teamster' -notin $result.objects -or 'SM_RV_Teamster' -notin $result.objects) {
            throw 'Unexpected Teamster receipt'
        }
        foreach($name in $result.objects) {
            if(!(Test-Path -LiteralPath "$dir/Content/Revolutionary/Characters/Teamster/$name.uasset" -PathType Leaf)) {throw "Missing $name"}
        }
        Write-Output "Verified Teamster import. $report"
    }
} finally {
    $env:REV_TEAMSTER_SOURCE=$priorSource
    $env:REV_TEAMSTER_RECEIPT=$priorReceipt
}
