<#
.SYNOPSIS
Build and run the CPU-only homestead frontage sweeps with LLVM-MinGW.
.DESCRIPTION
Uses the same C++17 warning and optimization flags as Test-Portable.ps1.
Runs both programs sequentially and keeps all generated files in OutDir.
No Unreal executable, graphics device or player save is opened.
.EXAMPLE
./tools/Test-Frontage.ps1 -Compiler (Get-Command clang++.exe).Source -OutDir '../frontage-check'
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

# Resolve the compiler before creating output. Accept an explicit path or PATH.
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

function Invoke-FrontageCompiler {
    param([string[]]$Arguments)
    & $cxx @Arguments 2>&1 | Tee-Object -FilePath $compilerLog -Append
    if ($LASTEXITCODE -ne 0) {
        throw "Frontage build failed with exit code $LASTEXITCODE for $($Arguments[-1])"
    }
}

Write-Output "CPU frontage sweeps | $build"
Invoke-FrontageCompiler -Arguments @('--version')

# Rebuild the shared simulation object so changed headers are always included.
$villageObject = Join-Path $build 'Village.o'
Invoke-FrontageCompiler -Arguments ($flags + @('-c', (Join-Path $domain 'Village.cpp'), '-o', $villageObject))

foreach ($name in @('Frontage', 'FrontageEdges')) {
    $exe = Join-Path $build "$name.exe"
    Invoke-FrontageCompiler -Arguments ($flags + @((Join-Path $PSScriptRoot "$name.cpp"), $villageObject, '-static', '-o', $exe))
    Write-Output "Running $name"
    if ($name -eq 'Frontage') {
        & $exe (Join-Path $build 'results.json') 2>&1 | Tee-Object -FilePath (Join-Path $build "$name.txt")
    } else {
        & $exe 2>&1 | Tee-Object -FilePath (Join-Path $build "$name.txt")
    }
    if ($LASTEXITCODE -ne 0) {
        throw "$name failed with exit code $LASTEXITCODE"
    }
}
Write-Output 'PASS | Both CPU frontage sweeps completed.'
