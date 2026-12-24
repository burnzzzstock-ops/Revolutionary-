#requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('Plan','Check','Test','Package')][string]$Action,
    [Parameter(Mandatory)][string]$Project,
    [Parameter(Mandatory)][string]$EngineRoot,
    [Parameter(Mandatory)][string]$RunDir,
    [Parameter(Mandatory)][string]$LeaseFile,
    [ValidateSet('Development','Shipping')][string]$Configuration = 'Development',
    [string]$TestFilter = 'Revolutionary',
    [string]$KitDir,
    [string]$Receipt,
    [ValidateRange(1,8)][int]$Jobs = 2,
    [string]$Python = 'python'
)
$ErrorActionPreference = 'Stop'
$arguments = @('-B', (Join-Path $PSScriptRoot 'release.py'), $Action.ToLowerInvariant(),
    '--project', $Project, '--engine', $EngineRoot, '--run', $RunDir, '--lease', $LeaseFile,
    '--config', $Configuration, '--filter', $TestFilter, '--jobs', $Jobs)
if ($KitDir) { $arguments += @('--kit', $KitDir) }
if ($Receipt) { $arguments += @('--receipt', $Receipt) }
& $Python @arguments
if ($LASTEXITCODE -ne 0) { throw "Release action $Action failed ($LASTEXITCODE). See diagnostics above." }
