#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$EngineRoot,
    [Parameter(Mandatory)][string]$ProjectDir,
    [Parameter(Mandatory)][string]$MeshRoot,
    [Parameter(Mandatory)][string]$KitManifest,
    [Parameter(Mandatory)][string]$EvidenceRoot,
    [Parameter(Mandatory)][string]$CacheRoot,
    [Parameter(Mandatory)][string]$LockPath,
    [ValidateSet('Import','Verify')][string]$Action='Import'
)
$ErrorActionPreference='Stop'
$dir=(Resolve-Path -LiteralPath $ProjectDir).Path
$authoring=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
if($dir.Equals($authoring,[StringComparison]::OrdinalIgnoreCase)){throw 'Use a separate project copy'}
$project=(Resolve-Path -LiteralPath (Join-Path $dir 'Revolutionary.uproject')).Path
$editor=(Resolve-Path -LiteralPath (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe')).Path
$version=Get-Content -LiteralPath (Join-Path $EngineRoot 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
if($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 9){throw 'Expected Unreal 5.9'}
$source=(Resolve-Path -LiteralPath $MeshRoot).Path
$kit=(Resolve-Path -LiteralPath $KitManifest).Path
& python -B "$PSScriptRoot/check.py" --meshes $source --kit-manifest $kit
if($LASTEXITCODE){throw 'Offline homestead validation failed'}
$evidence=(New-Item -ItemType Directory -Force -Path $EvidenceRoot).FullName
$id=$Action+'-'+[guid]::NewGuid().ToString('N')
$report=Join-Path $evidence ($id+'.json')
$log=Join-Path $evidence ($id+'.log')
$values=@{
    REV_HOMESTEAD_SOURCE=$source;REV_HOMESTEAD_KIT=$kit;REV_HOMESTEAD_ACTION=$Action;REV_HOMESTEAD_RECEIPT=$report
    TEMP=(Join-Path $CacheRoot 'Temp');TMP=(Join-Path $CacheRoot 'Temp')
    'UE-ZenDataPath'=(Join-Path $CacheRoot 'Zen');'UE-LocalDataCachePath'=(Join-Path $CacheRoot 'LocalDDC')
}
$prior=@{}
foreach($key in $values.Keys){$prior[$key]=[Environment]::GetEnvironmentVariable($key,'Process')}
try {
    foreach($key in 'TEMP','UE-ZenDataPath','UE-LocalDataCachePath'){New-Item -ItemType Directory -Force -Path $values[$key] | Out-Null}
    foreach($key in $values.Keys){[Environment]::SetEnvironmentVariable($key,$values[$key],'Process')}
    & "$PSScriptRoot/../../Tools/With-GpuLease.ps1" -LockPath $LockPath -Task {
        $argsList=@(('"'+$project+'"'),('-ExecutePythonScript="'+$PSScriptRoot+'/import_homestead.py"'),
            '-RenderOffscreen','-unattended','-NoSaveConfig','-d3d11','-nop4','-nosplash','-nosound',
            '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False',
            '-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75',
            '-DDC=(InstalledEnginePak,ZenLocal,Local(DeprecationWarning=false))',
            ('-UserDir="'+$dir+'/Saved/HomesteadUser"'),('-abslog="'+$log+'"'))
        $process=Start-Process -FilePath $editor -ArgumentList $argsList -WindowStyle Hidden -PassThru
        if(!$process.WaitForExit(600000)){$process.Kill();throw 'Homestead editor run exceeded ten minutes'}
        if($process.ExitCode -or !(Test-Path -LiteralPath $report) -or
            !(Select-String -LiteralPath $log -SimpleMatch ('RV_HOMESTEAD_PASS '+$Action) -Quiet)){
            throw "Homestead $Action failed. Inspect $log"
        }
        & python -B "$PSScriptRoot/check.py" --meshes $source --kit-manifest $kit --receipt $report --content (Join-Path $dir 'Content')
        if($LASTEXITCODE){throw 'Unreal receipt verification failed'}
        Write-Output $report
    }
} finally {
    foreach($key in $values.Keys){[Environment]::SetEnvironmentVariable($key,$prior[$key],'Process')}
}
