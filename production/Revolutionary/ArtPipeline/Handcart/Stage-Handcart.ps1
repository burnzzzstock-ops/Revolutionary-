#requires -Version 7.0
[CmdletBinding()]
param(
 [Parameter(Mandatory)][string]$EngineRoot,
 [string]$AuthoringProject=(Join-Path $PSScriptRoot '../..'),
 [Parameter(Mandatory)][string]$ProjectDir,
 [Parameter(Mandatory)][string]$MeshRoot,
 [Parameter(Mandatory)][string]$KitManifest,
 [Parameter(Mandatory)][string]$EvidenceRoot,
 [Parameter(Mandatory)][string]$CacheRoot,
 [Parameter(Mandatory)][string]$LockPath,
 [ValidateSet('Import','Verify')][string]$Action='Import'
)
$ErrorActionPreference='Stop'
$authoring=(Resolve-Path -LiteralPath $AuthoringProject).Path
$copy=(Resolve-Path -LiteralPath $ProjectDir).Path
if($copy.Equals($authoring,[StringComparison]::OrdinalIgnoreCase)){throw 'Use an isolated project copy'}
$project=(Resolve-Path -LiteralPath (Join-Path $copy 'Revolutionary.uproject')).Path
$editor=(Resolve-Path -LiteralPath (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe')).Path
$version=Get-Content (Join-Path $EngineRoot 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
if($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 9){throw 'Expected UE 5.9'}
$source=(Resolve-Path -LiteralPath $MeshRoot).Path
$kit=(Resolve-Path -LiteralPath $KitManifest).Path
$pipeline=Join-Path $authoring 'ArtPipeline'
& python -B "$PSScriptRoot/check_export.py" --assets $source --pipeline $pipeline --kit-manifest $kit
if($LASTEXITCODE){throw 'Handcart source checks failed'}
$evidence=(New-Item -ItemType Directory -Force -Path $EvidenceRoot).FullName
$id=$Action+'-'+[guid]::NewGuid().ToString('N')
$receipt=Join-Path $evidence ($id+'.json');$log=Join-Path $evidence ($id+'.log')
$values=@{
 REV_HANDCART_ACTION=$Action;REV_HANDCART_SOURCE=$source;REV_HANDCART_KIT=$kit;REV_HANDCART_PIPELINE=$pipeline;REV_HANDCART_RECEIPT=$receipt
 TEMP=(Join-Path $CacheRoot 'Temp');TMP=(Join-Path $CacheRoot 'Temp')
 'UE-ZenDataPath'=(Join-Path $CacheRoot 'Zen');'UE-LocalDataCachePath'=(Join-Path $CacheRoot 'LocalDDC')
}
$prior=@{};foreach($key in $values.Keys){$prior[$key]=[Environment]::GetEnvironmentVariable($key,'Process')}
try{
 foreach($key in 'TEMP','UE-ZenDataPath','UE-LocalDataCachePath'){New-Item -ItemType Directory -Force -Path $values[$key] | Out-Null}
 foreach($key in $values.Keys){[Environment]::SetEnvironmentVariable($key,$values[$key],'Process')}
 & (Join-Path $authoring 'Tools/With-GpuLease.ps1') -LockPath $LockPath -Task {
  $arguments=@(('"'+$project+'"'),('-ExecutePythonScript="'+$PSScriptRoot+'/import_handcart.py"'),
    '-RenderOffscreen','-unattended','-NoSaveConfig','-d3d11','-nop4','-nosplash','-nosound',
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False',
    '-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75',
    '-DDC=(InstalledEnginePak,ZenLocal,Local(DeprecationWarning=false))',
    ('-UserDir="'+$copy+'/Saved/HandcartUser"'),('-abslog="'+$log+'"'))
  $process=Start-Process -FilePath $editor -ArgumentList $arguments -WindowStyle Hidden -PassThru
  if(!$process.WaitForExit(600000)){$process.Kill();throw 'Handcart run exceeded ten minutes'}
  if($process.ExitCode -or !(Test-Path -LiteralPath $receipt) -or !(Select-String -LiteralPath $log -SimpleMatch ('RV_HANDCART_PASS '+$Action) -Quiet)){
    throw "Handcart $Action failed. Inspect $log"
  }
  & python -B "$PSScriptRoot/check_export.py" --assets $source --pipeline $pipeline --kit-manifest $kit --receipt $receipt --content (Join-Path $copy 'Content')
  if($LASTEXITCODE){throw 'Handcart receipt validation failed'}
  Write-Output $receipt
 }
}finally{foreach($key in $values.Keys){[Environment]::SetEnvironmentVariable($key,$prior[$key],'Process')}}
