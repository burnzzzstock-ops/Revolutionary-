#requires -Version 7.0
[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateSet('Preflight','Clone','Build')][string]$Action='Preflight',
    [Parameter(Mandatory)][string]$EngineRoot,
    [ValidateSet('5.9','5.8')][string]$EngineVersion='5.9',
    [string]$ProjectRoot=(Join-Path $PSScriptRoot '..'),
    [Parameter(Mandatory)][string]$CopiesRoot
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
function Absolute([string]$Value) {
    return [IO.Path]::TrimEndingDirectorySeparator([IO.Path]::GetFullPath($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Value)))
}
function Within([string]$Child,[string]$Parent) {
    return $Child.Equals($Parent,[StringComparison]::OrdinalIgnoreCase) -or
        $Child.StartsWith($Parent+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)
}
function NoLinks([string]$Path) {
    # A reparse point could make a seemingly separate copy write back into its source.
    $at=$Path
    while($at) {
        if(Test-Path -LiteralPath $at) {
            $entry=Get-Item -LiteralPath $at -Force
            if($entry.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Reparse point is not a supported copy path: $at"}
        }
        $next=Split-Path -Parent $at
        if($next -eq $at){break}
        $at=$next
    }
}
$source=Absolute $ProjectRoot
$engine=Absolute $EngineRoot
$copies=Absolute $CopiesRoot
$clone=Join-Path $copies "UE-$EngineVersion/Revolutionary"
$descriptor=Join-Path $source 'Revolutionary.uproject'
$project=Join-Path $clone 'Revolutionary.uproject'
$marker=Join-Path $clone '.revolutionary-engine-copy.json'
$build=Join-Path $engine 'Engine/Build/BatchFiles/Build.bat'
$versionFile=Join-Path $engine 'Engine/Build/Build.version'
$problems=[Collections.Generic.List[string]]::new()
$actual='unknown'
foreach($required in @(
    'Engine/Build/Build.version',
    'Engine/Build/BatchFiles/Build.bat',
    'Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll',
    'Engine/Binaries/Win64/UnrealEditor.exe',
    'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
)) {
    $file=Join-Path $engine $required
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){$problems.Add("Missing engine file: $required")}
    elseif((Get-Item -LiteralPath $file).Length -eq 0){$problems.Add("Empty engine file: $required")}
}
if(Test-Path -LiteralPath $versionFile -PathType Leaf) {
    try {
        $info=Get-Content -LiteralPath $versionFile -Raw | ConvertFrom-Json
        if($info.MajorVersion -isnot [long] -and $info.MajorVersion -isnot [int]){throw 'MajorVersion is not an integer'}
        if($info.MinorVersion -isnot [long] -and $info.MinorVersion -isnot [int]){throw 'MinorVersion is not an integer'}
        $actual="$($info.MajorVersion).$($info.MinorVersion)"
        if($actual -notin @('5.9','5.8')){$problems.Add("Unsupported engine version: $actual")}
        elseif($actual -ne $EngineVersion){$problems.Add("Requested $EngineVersion but this engine reports $actual")}
    } catch {$problems.Add("Invalid Build.version: $($_.Exception.Message)")}
}
foreach($required in @('Revolutionary.uproject','Source/Revolutionary.Target.cs','Source/RevolutionaryEditor.Target.cs','Source/Revolutionary/Revolutionary.Build.cs')) {
    if(!(Test-Path -LiteralPath (Join-Path $source $required) -PathType Leaf)){$problems.Add("Missing project file: $required")}
}
if(!(Test-Path -LiteralPath (Join-Path $source 'Config') -PathType Container)){$problems.Add('Missing project Config directory')}
if(Test-Path -LiteralPath $descriptor -PathType Leaf) {
    try {$null=Get-Content -LiteralPath $descriptor -Raw | ConvertFrom-Json}
    catch {$problems.Add('Project descriptor is not valid JSON')}
}
try {
    NoLinks $source;NoLinks $engine;NoLinks $clone
    foreach($pair in @(@($clone,$source),@($source,$clone),@($clone,$engine),@($engine,$clone))) {
        if(Within $pair[0] $pair[1]){throw 'Engine copy must not overlap its source project or the engine installation'}
    }
} catch {$problems.Add($_.Exception.Message)}
$report=[ordered]@{
    Action=$Action;Ready=($problems.Count -eq 0);Requested=$EngineVersion;Detected=$actual
    Role=$(if($EngineVersion -eq '5.9'){'primary'}else{'fallback'})
    Source=$source;Engine=$engine;Copy=$clone;Problems=@($problems.ToArray())
    Toolchain='Not launched or verified. The selected engine UBT validates MSVC and Windows SDK during Build.'
    EngineExecution='None'
}
if($Action -eq 'Preflight'){return [pscustomobject]$report}
if($problems.Count){throw ($problems -join [Environment]::NewLine)}
if($Action -eq 'Clone') {
    if(Test-Path -LiteralPath $clone){throw "Copy already exists; choose a fresh CopiesRoot. Nothing overwritten: $clone"}
    $files=@()
    foreach($branch in @('Source','Config')) {
        $folder=Join-Path $source $branch
        $entries=@(Get-ChildItem -LiteralPath $folder -Recurse -Force)
        if($entries | Where-Object {$_.Attributes -band [IO.FileAttributes]::ReparsePoint}){throw "Linked source entries are not supported: $branch"}
        $files+=@($entries | Where-Object {
            !$_.PSIsContainer -and (($_.Extension -in @('.h','.hpp','.c','.cpp','.cc','.inl','.cs') -and $branch -eq 'Source') -or
                                   ($_.Extension -eq '.ini' -and $branch -eq 'Config'))
        })
    }
    if(!$PSCmdlet.ShouldProcess($clone,"Create independent $EngineVersion source/config copy")){return [pscustomobject]$report}
    $null=New-Item -ItemType Directory -Path $clone
    foreach($file in $files) {
        $relative=[IO.Path]::GetRelativePath($source,$file.FullName)
        $target=Join-Path $clone $relative
        $null=New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force
        Copy-Item -LiteralPath $file.FullName -Destination $target
    }
    Copy-Item -LiteralPath $descriptor -Destination $project
    $data=Get-Content -LiteralPath $project -Raw | ConvertFrom-Json
    $data.EngineAssociation=$EngineVersion
    $data | ConvertTo-Json -Depth 32 | Set-Content -LiteralPath $project -Encoding utf8NoBOM
    [ordered]@{Schema=1;EngineVersion=$EngineVersion;EngineRoot=$engine;SourceRoot=$source;CreatedUtc=[DateTime]::UtcNow.ToString('o')} |
        ConvertTo-Json | Set-Content -LiteralPath $marker -Encoding utf8NoBOM
    $report['CopiedFiles']=$files.Count+1
    return [pscustomobject]$report
}
if(!(Test-Path -LiteralPath $marker -PathType Leaf) -or !(Test-Path -LiteralPath $project -PathType Leaf)) {
    throw 'Build requires a previously created engine-specific copy. Run Clone first.'
}
$identity=Get-Content -LiteralPath $marker -Raw | ConvertFrom-Json
$copyProject=Get-Content -LiteralPath $project -Raw | ConvertFrom-Json
if($identity.Schema -ne 1 -or $identity.EngineVersion -ne $EngineVersion -or
   !(Absolute $identity.EngineRoot).Equals($engine,[StringComparison]::OrdinalIgnoreCase) -or
   !(Absolute $identity.SourceRoot).Equals($source,[StringComparison]::OrdinalIgnoreCase) -or
   $copyProject.EngineAssociation -ne $EngineVersion) {
    throw 'Copy identity, engine path or descriptor mismatch. Create a fresh copy; do not downgrade in place.'
}
$arguments=@('RevolutionaryEditor','Win64','Development',"-Project=$project",'-WaitMutex','-NoHotReloadFromIDE','-NoUBA','-MaxParallelActions=2')
$report['BuildArguments']=$arguments
if(!$PSCmdlet.ShouldProcess($clone,"Compile RevolutionaryEditor using UE $EngineVersion; no editor launch")){return [pscustomobject]$report}
$logs=(New-Item -ItemType Directory -Path (Join-Path $clone 'Saved/Logs') -Force).FullName
$cache=(New-Item -ItemType Directory -Path (Join-Path $clone 'Local/EngineCache') -Force).FullName
$log=Join-Path $logs ('EditorCompile-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')+'.log')
$priorZen=[Environment]::GetEnvironmentVariable('UE-ZenDataPath','Process')
$priorCache=[Environment]::GetEnvironmentVariable('UE-LocalDataCachePath','Process')
try {
    [Environment]::SetEnvironmentVariable('UE-ZenDataPath',(Join-Path $cache 'Zen'),'Process')
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',(Join-Path $cache 'DDC'),'Process')
    & $build @arguments 2>&1 | Tee-Object -FilePath $log | Out-Host
    if($LASTEXITCODE -ne 0){throw "UE $EngineVersion editor compile failed ($LASTEXITCODE); inspect $log"}
    $module=Join-Path $clone 'Binaries/Win64/UnrealEditor-Revolutionary.dll'
    if(!(Test-Path -LiteralPath $module -PathType Leaf) -or (Get-Item -LiteralPath $module).Length -eq 0) {
        throw "Build returned success but the editor module is missing or empty; inspect $log"
    }
} finally {
    [Environment]::SetEnvironmentVariable('UE-ZenDataPath',$priorZen,'Process')
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$priorCache,'Process')
}
$report.EngineExecution='Editor target compiled; editor not launched'
$report['Log']=$log
$report['EditorModule']=$module
$report['EditorModuleSha256']=(Get-FileHash -LiteralPath $module).Hash
[pscustomobject]$report
