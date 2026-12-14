#requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$RunDir,
    [Parameter(Mandatory)][ValidatePattern('^[0-9A-Fa-f]{64}$')][string]$ExpectedSha256,
    [string]$Python = 'python'
)
$ErrorActionPreference = 'Stop'
$receiptPath = Join-Path $RunDir 'complete.json'
if ((Get-FileHash -LiteralPath $receiptPath -Algorithm SHA256).Hash -ne $ExpectedSha256) {
    throw 'Completion record does not match the retained SHA-256.'
}
$receipt = Get-Content -LiteralPath $receiptPath -Raw -Encoding UTF8 | ConvertFrom-Json
if ($receipt.action -ne 'package' -or $receipt.tests -lt 1) { throw 'Expected a tested package record.' }
foreach ($path in @('commands.json','preflight.json','input.json','source.json','automation/index.json','artifact.json')) {
    if ((Get-FileHash -LiteralPath (Join-Path $RunDir $path) -Algorithm SHA256).Hash -ne $receipt.sha256.$path) {
        throw "Evidence changed or missing: $path"
    }
}
if ($receipt.kit_checked -and (Get-FileHash -LiteralPath (Join-Path $RunDir 'kit.json') -Algorithm SHA256).Hash -ne $receipt.sha256.'kit.json') {
    throw 'Kit report mismatch.'
}
& $Python -B (Join-Path $PSScriptRoot 'manifest.py') verify (Join-Path $RunDir 'archive') (Join-Path $RunDir 'artifact.json') --pin $receipt.sha256.'artifact.json'
if ($LASTEXITCODE -ne 0) { throw 'Packaged file integrity check failed.' }
Write-Output 'Verified package bytes and build evidence. Interactive runtime QA is separate.'
