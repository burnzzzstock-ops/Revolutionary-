#requires -Version 7.0
[CmdletBinding()]
param([string]$ScratchRoot=(Join-Path $PSScriptRoot '../Saved/ToolTests'))
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$tool=Join-Path $PSScriptRoot 'Unreal-Isolated.ps1'
$run=(New-Item -ItemType Directory -Path (Join-Path $ScratchRoot ([guid]::NewGuid().ToString('N'))) -Force).FullName
$script:checks=0
function Check([bool]$Condition,[string]$Message) {
    $script:checks++
    if(!$Condition){throw "FAIL $Message"}
}
function Reject([scriptblock]$Task,[string]$Message) {
    $rejected=$false
    try {$null=& $Task}catch {$rejected=$true}
    Check $rejected $Message
}
function Put([string]$Path,[string]$Text) {
    $null=New-Item -ItemType Directory -Path (Split-Path -Parent $Path) -Force
    Set-Content -LiteralPath $Path -Value $Text -Encoding utf8NoBOM
}
function Engine([string]$Version) {
    $path=Join-Path $run "Engine-$Version"
    Put (Join-Path $path 'Engine/Build/Build.version') ('{"MajorVersion":5,"MinorVersion":'+$Version.Split('.')[1]+',"PatchVersion":0}')
    foreach($file in @('Engine/Build/BatchFiles/Build.bat','Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll','Engine/Binaries/Win64/UnrealEditor.exe','Engine/Binaries/Win64/UnrealEditor-Cmd.exe')) {
        Put (Join-Path $path $file) 'Synthetic fixture only. Must never execute.'
    }
    return $path
}
$source=Join-Path $run 'Source project with spaces'
Put (Join-Path $source 'Revolutionary.uproject') '{"FileVersion":3,"EngineAssociation":"5.9","Modules":[{"Name":"Revolutionary","Type":"Runtime"}]}'
foreach($file in @('Source/Revolutionary.Target.cs','Source/RevolutionaryEditor.Target.cs','Source/Revolutionary/Revolutionary.Build.cs','Source/Revolutionary/Domain/Sample.h','Config/DefaultGame.ini')) {
    Put (Join-Path $source $file) 'Synthetic source fixture'
}
foreach($file in @('Content/NewerAsset.uasset','Binaries/old.dll','Saved/old.sav','Intermediate/stale.obj','.git/config','Source/not-code.obj')) {
    Put (Join-Path $source $file) 'Must not copy'
}
$before=(Get-FileHash -LiteralPath (Join-Path $source 'Revolutionary.uproject')).Hash
$primary=Engine '5.9';$fallback=Engine '5.8';$old=Engine '5.7'
$copies=Join-Path $run 'Independent copies'
$args59=@{EngineRoot=$primary;EngineVersion='5.9';ProjectRoot=$source;CopiesRoot=$copies}
$args58=@{EngineRoot=$fallback;EngineVersion='5.8';ProjectRoot=$source;CopiesRoot=$copies}
$plan=& $tool @args59
Check ($plan.Ready -and $plan.Role -eq 'primary' -and $plan.EngineExecution -eq 'None') '5.9 structural preflight'
Check (!(Test-Path -LiteralPath $copies)) 'preflight writes no copy directories'
$plan=& $tool @args58
Check ($plan.Ready -and $plan.Role -eq 'fallback') 'explicit 5.8 fallback preflight'
$mismatch=& $tool -EngineRoot $fallback -EngineVersion 5.9 -ProjectRoot $source -CopiesRoot $copies
Check (!$mismatch.Ready) 'requested versus installed version mismatch'
$unsupported=& $tool -EngineRoot $old -ProjectRoot $source -CopiesRoot $copies
Check (!$unsupported.Ready) 'unsupported installed engine'
$missing=& $tool -EngineRoot (Join-Path $run 'not-downloaded') -ProjectRoot $source -CopiesRoot $copies
Check (!$missing.Ready -and $missing.Problems.Count -ge 5) 'incomplete install rejection'
$nested=& $tool -EngineRoot $primary -ProjectRoot $source -CopiesRoot (Join-Path $source 'Copies')
Check (!$nested.Ready) 'in-place project copy rejected'
$nested=& $tool -EngineRoot $primary -ProjectRoot $source -CopiesRoot (Join-Path $primary 'Copies')
Check (!$nested.Ready) 'engine installation copy rejected'
$null=& $tool @args59 -Action Clone -WhatIf
Check (!(Test-Path -LiteralPath $copies)) 'clone WhatIf writes nothing'
$copy59=& $tool @args59 -Action Clone -Confirm:$false
$copy58=& $tool @args58 -Action Clone -Confirm:$false
Check ($copy59.CopiedFiles -eq 6 -and $copy58.CopiedFiles -eq 6) 'only necessary source/config and descriptor copied'
Check ($copy59.Copy -ne $copy58.Copy) 'engine copies are separate'
foreach($pair in @(@($copy59,'5.9'),@($copy58,'5.8'))) {
    $copy=$pair[0].Copy
    $descriptor=Get-Content -LiteralPath (Join-Path $copy 'Revolutionary.uproject') -Raw | ConvertFrom-Json
    Check ($descriptor.EngineAssociation -eq $pair[1]) 'association changed only in matching copy'
    foreach($excluded in @('Content','Binaries','Saved','Intermediate','.git','Source/not-code.obj')) {
        Check (!(Test-Path -LiteralPath (Join-Path $copy $excluded))) "excluded $excluded"
    }
    Check ((Get-FileHash -LiteralPath (Join-Path $copy 'Source/Revolutionary/Domain/Sample.h')).Hash -eq
           (Get-FileHash -LiteralPath (Join-Path $source 'Source/Revolutionary/Domain/Sample.h')).Hash) 'source content preserved'
}
Check ((Get-FileHash -LiteralPath (Join-Path $source 'Revolutionary.uproject')).Hash -eq $before) 'original 5.9 descriptor untouched'
Reject {& $tool @args59 -Action Clone -Confirm:$false} 'existing copy never overwritten'
$zen=[Environment]::GetEnvironmentVariable('UE-ZenDataPath','Process')
$cache=[Environment]::GetEnvironmentVariable('UE-LocalDataCachePath','Process')
$dry=& $tool @args58 -Action Build -WhatIf
Check ($dry.EngineExecution -eq 'None' -and $dry.BuildArguments[0] -eq 'RevolutionaryEditor') 'build dry run only'
Check (!(Test-Path -LiteralPath (Join-Path $copy58.Copy 'Saved'))) 'build WhatIf creates no logs'
Check (!(Test-Path -LiteralPath (Join-Path $copy58.Copy 'Local'))) 'build WhatIf creates no cache'
Check ([Environment]::GetEnvironmentVariable('UE-ZenDataPath','Process') -eq $zen -and
       [Environment]::GetEnvironmentVariable('UE-LocalDataCachePath','Process') -eq $cache) 'build WhatIf leaves process environment unchanged'
$identity=Join-Path $copy58.Copy '.revolutionary-engine-copy.json'
$data=Get-Content -LiteralPath $identity -Raw | ConvertFrom-Json
$data.EngineVersion='5.9';$data | ConvertTo-Json | Set-Content -LiteralPath $identity -Encoding utf8NoBOM
Reject {& $tool @args58 -Action Build -WhatIf} 'cross-version marker blocks compile'
Put (Join-Path $old 'Engine/Build/Build.version') '{broken-json'
$broken=& $tool -EngineRoot $old -ProjectRoot $source -CopiesRoot $copies
Check (!$broken.Ready) 'malformed version rejected'
"PASS | $script:checks synthetic tool checks | no engine command, editor, installer or real compile executed | $run"
