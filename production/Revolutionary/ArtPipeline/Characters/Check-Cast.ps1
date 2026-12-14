#requires -Version 7
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Kit,
      [string]$Compiler="clang++.exe",
      [string]$Python="python",
      [string]$Evidence)
$ErrorActionPreference="Stop"
$project=(Resolve-Path "$PSScriptRoot/../..").Path
$src=Join-Path $project "Source/Revolutionary"
if(!$Evidence){$Evidence=Join-Path $project "Saved/CastChecks"}
$out=(New-Item -ItemType Directory -Force -Path $Evidence).FullName
$cc=(Get-Command -CommandType Application -Name $Compiler).Source
& "$PSScriptRoot/Stage-Cast.ps1" -Action Check -Kit $Kit -Python $Python
& $Python -B "$PSScriptRoot/test_contract.py" $Kit $out
if($LASTEXITCODE){throw "Asset contract rejection checks failed"}
& $Python -B -c "import ast,pathlib,sys;[ast.parse(p.read_text(encoding='utf8'),filename=str(p)) for p in pathlib.Path(sys.argv[1]).glob('*.py')]" $PSScriptRoot
if($LASTEXITCODE){throw "Python parser failed"}
$exe=Join-Path $out "check-cast.exe"
& $cc -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -static -fno-exceptions -fno-rtti -I $src -I "$src/Domain" "$PSScriptRoot/check_cast.cpp" "$src/Domain/Village.cpp" -o $exe
if($LASTEXITCODE){throw "Character projection build failed"}
& $exe
if($LASTEXITCODE){throw "Character projection checks failed"}
