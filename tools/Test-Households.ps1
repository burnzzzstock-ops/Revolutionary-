<#
.SYNOPSIS
Build and run the CPU-only household geometry and saved-state sweeps.
.DESCRIPTION
Uses the portable C++17 warning and optimization flags. Runs both programs
sequentially and writes compiler logs, test logs, objects and executables only
under the required OutDir. The tests keep all save data in memory, including
malformed negative controls. No Unreal executable or graphics device is opened.
.EXAMPLE
./tools/Test-Households.ps1 -Compiler clang++.exe -OutDir '../household-check'
#>
[CmdletBinding()]
param(
    [ValidateNotNullOrEmpty()][string]$Compiler = 'clang++.exe',
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$OutDir
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$source = Join-Path $repo 'production/Revolutionary/Source/Revolutionary'
$domain = Join-Path $source 'Domain'

if (Test-Path -LiteralPath $Compiler -PathType Leaf) {
    $cxx = (Get-Item -LiteralPath $Compiler).FullName
} else {
    $cxx = (Get-Command -Name $Compiler -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
}
$build = (New-Item -ItemType Directory -Path $OutDir -Force).FullName
$compilerLog = Join-Path $build 'compiler.txt'
$flags = @(
    '-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror',
    '-fno-exceptions', '-fno-rtti', '-I', $source, '-I', $domain
)

function Invoke-HouseholdCompiler {
    param([string[]]$Arguments)
    & $cxx @Arguments 2>&1 | Tee-Object -FilePath $compilerLog -Append
    if ($LASTEXITCODE -ne 0) {
        throw "Household build failed with exit code $LASTEXITCODE for $($Arguments[-1])"
    }
}

Write-Output "CPU household sweeps | $build"
Invoke-HouseholdCompiler -Arguments @('--version')
$villageObject = Join-Path $build 'Village.o'
Invoke-HouseholdCompiler -Arguments ($flags + @('-c', (Join-Path $domain 'Village.cpp'), '-o', $villageObject))

foreach ($name in @('HouseholdGeometry', 'HouseholdReplay')) {
    $exe = Join-Path $build "$name.exe"
    Invoke-HouseholdCompiler -Arguments ($flags + @((Join-Path $PSScriptRoot "$name.cpp"), $villageObject, '-static', '-o', $exe))
    Write-Output "Running $name"
    Push-Location -LiteralPath $build
    try {
        & $exe 2>&1 | Tee-Object -FilePath (Join-Path $build "$name.txt")
        if ($LASTEXITCODE -ne 0) {
            throw "$name failed with exit code $LASTEXITCODE"
        }
    } finally {
        Pop-Location
    }
}
Write-Output 'PASS | Both CPU household sweeps completed.'
