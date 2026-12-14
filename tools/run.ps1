param([string]$Godot = '', [switch]$Editor)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path -Parent $PSScriptRoot
if (-not $Godot) {
    $command = Get-Command godot, godot4 -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($command) { $Godot = $command.Source }
}
if (-not $Godot) {
    $packageRoot = Join-Path $env:LOCALAPPDATA 'Microsoft\WinGet\Packages'
    $package = Get-ChildItem -LiteralPath $packageRoot -Directory -Filter 'GodotEngine.GodotEngine_*' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($package) {
        $candidate = Get-ChildItem -LiteralPath $package.FullName -File -Recurse -Filter 'Godot*_win64.exe' | Select-Object -First 1
        if ($candidate) { $Godot = $candidate.FullName }
    }
}
if (-not $Godot -or -not (Test-Path -LiteralPath $Godot)) { throw 'Godot 4.7.2 is required. Pass -Godot with its executable path.' }
$arguments = @('--path', (Join-Path $repoPath 'prototype'))
if ($Editor) { $arguments += '--editor' }
if (-not $Editor -and -not (Test-Path -LiteralPath (Join-Path $repoPath 'prototype/.godot/imported'))) {
    & $Godot @arguments --headless --import
    if ($LASTEXITCODE -ne 0) { throw 'Campaign asset import failed.' }
}
& $Godot @arguments
