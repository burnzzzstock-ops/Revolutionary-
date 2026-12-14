#requires -Version 7.0
[CmdletBinding()]
param(
    [ValidateSet("Plan","Build","Smoke","Play")][string]$Action='Plan',
    [Parameter(Mandatory)][string]$EngineRoot,
    [Parameter(Mandatory)][string]$LockPath,
    [string]$CacheRoot
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/..").Path
$project=(Resolve-Path "$root/Revolutionary.uproject").Path
$build=Join-Path $EngineRoot 'Engine/Build/BatchFiles/Build.bat'
$version=Join-Path $EngineRoot 'Engine/Build/Build.version'
$editor=Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$map=Join-Path $EngineRoot 'Engine/Content/Maps/Entry.umap'
$problems=@()
foreach ($required in $build,$version,$editor,$map) {
    if (!(Test-Path -LiteralPath $required -PathType Leaf)) { $problems+="Missing $required" }
}
if(Test-Path -LiteralPath $version) {
    $info=Get-Content -LiteralPath $version -Raw | ConvertFrom-Json
    if ($info.MajorVersion -ne 5 -or ($info.MinorVersion -ne 9 -and $info.MinorVersion -ne 8)) {
        $problems+="Expected UE 5.9 (production) or UE 5.8 (compatibility); found $($info.MajorVersion).$($info.MinorVersion)"
    } elseif ($info.MinorVersion -eq 8) {
        Write-Output 'Using UE 5.8 compatibility engine (UE 5.9 leads production).'
    }
}
$refRoot=Join-Path ${env:ProgramFiles(x86)} 'Reference Assemblies\Microsoft\Framework\.NETFramework'
$netFxFound=$false
foreach ($ver in @('v4.8.1','v4.8','v4.7.2')) {
    if (Test-Path -LiteralPath (Join-Path $refRoot "$ver\mscorlib.dll") -PathType Leaf) { $netFxFound=$true; break }
}
if (-not $netFxFound) {
    $problems+='Missing .NET Framework 4.7.2/4.8 Developer Pack (Targeting Pack). Install via Visual Studio Installer -> Individual components -> ".NET Framework 4.8 SDK" and ".NET Framework 4.8 targeting pack" (or winget install Microsoft.DotNet.Framework.DeveloperPack_4).'
}
$dotnetCmd=Get-Command dotnet -ErrorAction SilentlyContinue
if (-not $dotnetCmd) {
    $problems+='Missing dotnet CLI (.NET 8 SDK recommended for UnrealBuildTool / UAT).'
}
if ($Action -eq 'Plan') {
    Write-Output "Project $project"
    Write-Output "Build $build RevolutionaryEditor Win64 Development"
    Write-Output "Smoke $editor -game -VillageSmoke -NullRHI"
    $problems
    Write-Output 'Dry run. Use Release/Invoke-Release.ps1 -Action Plan for the compiler, SDK and packaging checks.'
    return
}
if ($problems.Count) {throw ($problems -join [Environment]::NewLine)}
$priorZen=[Environment]::GetEnvironmentVariable('UE-ZenDataPath','Process')
$priorCache=[Environment]::GetEnvironmentVariable('UE-LocalDataCachePath','Process')
try {
    if ($CacheRoot) {
        $cache=(New-Item -ItemType Directory -Force -Path $CacheRoot).FullName
        [Environment]::SetEnvironmentVariable('UE-ZenDataPath',(Join-Path $cache 'Zen'),'Process')
        [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',(Join-Path $cache 'DDC'),'Process')
    }
    & "$PSScriptRoot/With-GpuLease.ps1" -LockPath $LockPath -Task {
        & $build RevolutionaryEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
        if ($LASTEXITCODE) {throw "Editor build failed ($LASTEXITCODE)"}
        if ($Action -eq 'Build') {return}
        if ($Action -eq 'Play') {
            & $editor $project -game -windowed -ResX=1600 -ResY=900 -nop4
            if ($LASTEXITCODE) {throw "Editor game failed ($LASTEXITCODE)"}
            return
        }
        $logs=(New-Item -ItemType Directory -Path "$root/Saved/Logs" -Force).FullName
        $log=Join-Path $logs ("VillageSmoke-"+[guid]::NewGuid()+".log")
        & $editor $project -game -unattended -NullRHI -nosound -nosplash -nop4 -VillageSmoke "-abslog=$log"
        if ($LASTEXITCODE -or !(Test-Path $log) -or !(Select-String -Path $log -SimpleMatch 'REVOLUTIONARY_SMOKE_PASS' -Quiet)) {
            throw "Unreal smoke missing a successful exit or marker. Inspect $log"
        }
        Write-Output "PASS | Unreal in-memory village smoke | $log"
    }
} finally {
    [Environment]::SetEnvironmentVariable('UE-ZenDataPath',$priorZen,'Process')
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$priorCache,'Process')
}
