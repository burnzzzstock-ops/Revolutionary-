param([Parameter(Mandatory = $true)][string]$Godot)
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path -Parent $PSScriptRoot
$testWorkPath = Join-Path $repoPath 'work'
New-Item -ItemType Directory -Path $testWorkPath -Force | Out-Null
$importLog = Join-Path $testWorkPath 'asset-import.log'
& $Godot --headless --path (Join-Path $repoPath 'prototype') --log-file $importLog --import
if ($LASTEXITCODE -ne 0 -or (Get-Content -LiteralPath $importLog -Raw) -match 'SCRIPT ERROR|Parse Error|ERROR: Failed') { throw 'Campaign import failed' }
foreach ($test in @('test_campaign', 'test_battle', 'test_integration', 'test_return_fare', 'test_scene', 'test_recovery', 'test_recovery_scene', 'test_save_safety', 'test_colonial_actor', 'test_village_life', 'test_workforce', 'test_company_view', 'test_site_clearance', 'test_wagon_motion', 'test_repair_marks')) {
    $logPath = Join-Path $testWorkPath "$test.log"
    & $Godot --headless --path (Join-Path $repoPath 'prototype') --log-file $logPath --script "res://tests/$test.gd"
    if ($LASTEXITCODE -ne 0) { throw "$test failed with exit code $LASTEXITCODE" }
    if ((Get-Content -LiteralPath $logPath -Raw) -match 'SCRIPT ERROR|Assertion failed|Parse Error') { throw "$test reported a script error" }
}
$smokeLog = Join-Path $testWorkPath 'scene-smoke.log'
$savePath = (Join-Path $testWorkPath 'smoke-save.json').Replace('\','/')
& $Godot --headless --path (Join-Path $repoPath 'prototype') --log-file $smokeLog -- --smoke-test "--save-path=$savePath"
if ($LASTEXITCODE -ne 0 -or (Get-Content -LiteralPath $smokeLog -Raw) -notmatch 'SMOKE_TEST_PASS') { throw 'Scene smoke test failed' }
Write-Output 'All Revolutionary tests passed.'
