<#
.SYNOPSIS
Build and run the CPU-only Revolutionary test programs with LLVM-MinGW.
.EXAMPLE
.\Tools\Test-Portable.ps1 -Compiler (Get-Command clang++.exe).Source
.EXAMPLE
.\Tools\Test-Portable.ps1 -Compiler clang++.exe -OutDir '.\Tests\build'
#>
[CmdletBinding()]
param(
    [ValidateNotNullOrEmpty()][string]$Compiler = 'clang++.exe',
    [ValidateNotNullOrEmpty()][string]$OutDir = (Join-Path $PSScriptRoot '..\Tests\build')
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
$source = Join-Path $project 'Source\Revolutionary'
$domain = Join-Path $source 'Domain'
$tests = Join-Path $project 'Tests'

# Resolve before creating the build folder. Honor both explicit paths and PATH.
if (Test-Path -LiteralPath $Compiler -PathType Leaf) {
    $cxx = (Get-Item -LiteralPath $Compiler).FullName
} else {
    $cxx = (Get-Command -Name $Compiler -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
}
$build = (New-Item -ItemType Directory -Path $OutDir -Force).FullName
$flags = @(
    '-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror',
    '-fno-exceptions', '-fno-rtti', '-I', $source, '-I', $domain
)

function Invoke-PortableCompiler {
    param([string[]]$Arguments)
    & $cxx @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Portable build failed with exit code $LASTEXITCODE for $($Arguments[-1])"
    }
}

Write-Output "Portable tests | $build"
Invoke-PortableCompiler -Arguments @('--version')

# Always rebuild so changes to included headers are picked up. Reuse these
# objects across executables, linking only the desk suite to the interface.
$villageObject = Join-Path $build 'Village.o'
$deskObject = Join-Path $build 'FieldDesk.o'
Invoke-PortableCompiler -Arguments ($flags + @('-c', (Join-Path $domain 'Village.cpp'), '-o', $villageObject))
Invoke-PortableCompiler -Arguments ($flags + @('-c', (Join-Path $source 'Interface\FieldDesk.cpp'), '-o', $deskObject))

$storyObject = Join-Path $build 'StoryDesk.o'
Invoke-PortableCompiler -Arguments ($flags + @('-c', (Join-Path $source 'Interface\StoryDesk.cpp'), '-o', $storyObject))

foreach ($name in @('Counterattack','Aftercare','FieldArt','Homecoming','Mounted','Ranging','Relief','Riders','BritishHunt','SawyerRoad','RoadContact','WestHollow','Convoy','HomeFront','RaidCargo','ScoutParty','WagonAmbush','BirchInterface','Skirmish','Frontier','WatchTrail','WatchInterface','WinterInterface','PromiseInterface','PromiseJournal','PromiseEconomy','OrchardNative','RidgeEconomy','RidgeInterface','OrdersInterface','OrdersTests','OrdersJournal','ConvoyTests','HarvestInterface','SeasonFarm','FarmTraffic','MillTimeline','MillInterface','WarJournal','WarCampaign','WarInterface','MillRoad','MillTrade','CompanyMarch','FormationCodec','ServiceIdentity','YardTraffic','CombinedYard','YardJourney','YardTests','YardInterface','CareTests','CallPage','CallJourney','LensTests','ShiftYield','ShiftPage','WorkMotion','OnSiteTests','HouseholdPaths','ResidentsInterface','HomesteadTests','HomesteadCast','HomesteadInterface','CampVisit','ShiftInterfaceTests','ShiftReliefTests','CrossingDefenseTests','CrossingCastTests','AlliedPatrolTests','HouseholdTests', 'FamilyBook', 'CartPathTests', 'WoodlandTests', 'FieldWatch', 'Workforce', 'WorkforceStress', 'StaffingCodec', 'DraftTeamTests', 'WorkPathsTests', 'WorkBookTests', 'VillageTests', 'Stress', 'DeskJournal', 'Generals', 'Continuity', 'StoryTests', 'StoryInterface', 'CarriedInventory', 'RecoveryTests', 'RecoveryInterface', 'HouseholdRoster', 'HouseholdUpgrade', 'ClockTests', 'FamilyTests')) {
    Write-Output "Running $name"
    $exe = Join-Path $build "$name.exe"
    $inputs = @((Join-Path $tests "$name.cpp"))
    # Domain candidates compile independently; they do not enable new runtime rules.
    if ($name -notin @('ClockTests','FamilyTests')) { $inputs += $villageObject }
    if ($name -in @('WestHollow','Convoy','HomeFront','BirchInterface','WatchInterface','WinterInterface','PromiseInterface','PromiseJournal','PromiseEconomy','OrchardNative','RidgeEconomy','RidgeInterface','OrdersInterface','OrdersTests','OrdersJournal','ConvoyTests','HarvestInterface','MillTimeline','MillInterface','WarJournal','WarCampaign','WarInterface','ServiceIdentity','CombinedYard','YardJourney','YardInterface','CallPage','CallJourney','ShiftPage','OnSiteTests','ResidentsInterface','HomesteadInterface','CampVisit','ShiftInterfaceTests','StoryInterface','RecoveryInterface','Workforce','WorkBookTests','FieldWatch','FamilyBook')) { $inputs += @($deskObject, $storyObject) }
    if ($name -eq 'DeskJournal') { $inputs += $deskObject }
    Invoke-PortableCompiler -Arguments ($flags + $inputs + @('-static', '-o', $exe))
    if ($name -in @('WestHollow','Convoy','HomeFront','BirchInterface','WatchInterface','WinterInterface','PromiseInterface','PromiseJournal','PromiseEconomy','RidgeEconomy','OrchardNative')) {
        $journey = New-Item -ItemType Directory -Path (Join-Path $build ($name + '-' + [guid]::NewGuid().ToString('N')))
        Push-Location -LiteralPath $journey.FullName
        try { & $exe } finally { Pop-Location }
    } elseif ($name -eq 'MillTimeline') {
        $journey = New-Item -ItemType Directory -Path (Join-Path $build ('Mill-' + [guid]::NewGuid().ToString('N')))
        & $exe $journey.FullName
    } elseif ($name -eq 'HouseholdUpgrade') {
        & $exe (Join-Path $project 'Schemas')
    } elseif ($name -eq 'ShiftYield') {
        & $exe (Join-Path $project 'Schemas/completed-alder1-v6.sav') (Join-Path $project 'Schemas/completed-alder2-v6.sav')
    } elseif ($name -eq 'HouseholdRoster') {
        & $exe (Join-Path $project 'Schemas/completed-village6.sav') (Join-Path $project 'Schemas/completed-alder1-v6.sav') (Join-Path $project 'Schemas/completed-alder2-v6.sav')
    } elseif ($name -eq 'CarriedInventory') {
        & $exe (Join-Path $project 'Schemas/interrupted.sav') (Join-Path $project 'Schemas/succession.sav')
    } else {
        & $exe
    }
    if ($LASTEXITCODE -ne 0) { throw "$name failed with exit code $LASTEXITCODE" }
}
$inspector = Join-Path $build 'InspectSave.exe'
Invoke-PortableCompiler -Arguments ($flags + @((Join-Path $tests 'InspectSave.cpp'), $villageObject, '-static', '-o', $inspector))
& $inspector (Join-Path $project 'Schemas/interrupted.sav') (Join-Path $project 'Schemas/succession.sav')
if ($LASTEXITCODE -ne 0) { throw 'Native save inspection failed.' }
Write-Output 'PASS | All portable test programs completed.'
