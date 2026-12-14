#requires -Version 7.0
param(
    [Parameter(Mandatory)][string]$OutDir,
    [string]$Compiler = 'clang++.exe'
)
$ErrorActionPreference = 'Stop'
$Source = (Resolve-Path "$PSScriptRoot/../production/Revolutionary/Source/Revolutionary").Path
if (Test-Path -LiteralPath $OutDir) { throw 'Use a new output directory.' }
$OutDir=(New-Item -ItemType Directory -Path $OutDir).FullName
$flags = @('-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-Werror','-fno-exceptions','-fno-rtti','-I',$Source)
$object = Join-Path $OutDir 'Village.o'
$program = Join-Path $OutDir 'SurveyYards.exe'
& $Compiler @flags -c (Join-Path $Source 'Domain\Village.cpp') -o $object
if ($LASTEXITCODE -ne 0) { throw 'Domain compile failed' }
& $Compiler @flags (Join-Path $PSScriptRoot 'SurveyYards.cpp') $object -static -o $program
if ($LASTEXITCODE -ne 0) { throw 'Yard survey compile failed' }
& $program $OutDir | Tee-Object -FilePath (Join-Path $OutDir 'results.txt')
if ($LASTEXITCODE -ne 0) { throw 'Yard survey failed' }
