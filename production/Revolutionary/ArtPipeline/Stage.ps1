[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [Parameter(Mandatory)][string]$EngineRoot,
    [Parameter(Mandatory)][string]$Manifest,
    [Parameter(Mandatory)][string]$LockPath,
    [string]$KitName = 'Kit',
    [string[]]$Asset = @(),
    [string]$Python = 'python'
)
$ErrorActionPreference = 'Stop'
$directory = Split-Path -Parent $PSScriptRoot
$source = (Resolve-Path -LiteralPath $Manifest).Path
$leasePath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($LockPath)
$checks = @('-B', (Join-Path $PSScriptRoot 'check.py'), $source, '--kit-name', $KitName)
foreach ($name in $Asset) { $checks += @('--asset', $name) }
if (-not $PSCmdlet.ShouldProcess("/Game/Revolutionary/$KitName", 'Import checked Alder Brook static meshes')) {
    if ($WhatIfPreference) {
        & $Python @checks
        if ($LASTEXITCODE -ne 0) { throw "Offline validation failed with exit code $LASTEXITCODE" }
    }
    return
}

$project = (Resolve-Path -LiteralPath (Join-Path $directory 'Revolutionary.uproject')).Path
$editor = (Resolve-Path -LiteralPath (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe')).Path
$lease = (Resolve-Path -LiteralPath (Join-Path $directory 'Tools/With-GpuLease.ps1')).Path
$script = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot 'import_kit.py')).Path
$saved = (New-Item -ItemType Directory -Path (Join-Path $directory 'Saved') -Force).FullName
$plan = Join-Path $saved ("ArtPlan-" + [guid]::NewGuid() + '.json')
& $Python @checks --plan $plan
if ($LASTEXITCODE -ne 0) { throw "Offline validation failed with exit code $LASTEXITCODE" }
$expected = Get-Content -LiteralPath $plan -Raw -Encoding UTF8 | ConvertFrom-Json
& $lease -LockPath $leasePath -Task {
    $prior = @(Get-ChildItem -LiteralPath $saved -Filter 'KitImport-*.json' -File | ForEach-Object FullName)
    $restore = $env:REVOLUTIONARY_ART_PLAN
    try {
        $env:REVOLUTIONARY_ART_PLAN = $plan
        & $editor $project "-ExecutePythonScript=$script" -unattended -nop4 -nosplash -nosound -NoSaveConfig -RenderOffscreen -d3d11 "-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75"
        if ($LASTEXITCODE -ne 0) { throw "Editor exited with code $LASTEXITCODE. Check Saved/Logs." }
    } finally {
        $env:REVOLUTIONARY_ART_PLAN = $restore
    }
    $fresh = @(Get-ChildItem -LiteralPath $saved -Filter 'KitImport-*.json' -File |
        Where-Object { $_.FullName -notin $prior })
    if ($fresh.Count -ne 1) { throw "Expected one new import receipt. Found $($fresh.Count)." }
    $receipt = Get-Content -LiteralPath $fresh[0].FullName -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($receipt.manifest_sha256 -ne $expected.manifest_sha256 -or
        @($receipt.assets).Count -ne @($expected.meshes).Count -or
        (Compare-Object -ReferenceObject @($expected.meshes.object) -DifferenceObject @($receipt.assets.object) -CaseSensitive)) {
        throw "Import receipt does not match $plan"
    }
    Write-Output "Verified $(@($receipt.assets).Count) editor imports in $($receipt.engine). Receipt $($fresh[0].FullName)"
}
