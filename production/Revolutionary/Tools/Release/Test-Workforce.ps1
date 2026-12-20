#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [Parameter(Mandatory)][string]$OutputDir,
    [Parameter(Mandatory)][string]$LockPath
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $GameDir).Path
$exe=Join-Path $root 'Revolutionary.exe'
$target=[IO.Path]::GetFullPath($OutputDir)
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) {throw 'No game launcher.'}
if ($target -eq $root -or $target.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase) -or
    (Test-Path -LiteralPath $target)) {throw 'Use an empty new folder outside the game.'}
$null=New-Item -ItemType Directory -Path $target
$id=[Guid]::NewGuid().ToString('N')
& "$PSScriptRoot/../With-GpuLease.ps1" -LockPath $LockPath -Task {
    $checks=[ordered]@{
        'VillageSmoke'='REVOLUTIONARY_SMOKE_PASS'
        'VillageCastSmoke'='REVOLUTIONARY_CAST_PASS'
        "BirchSave=$id"='REVOLUTIONARY_BIRCH_SAVE_PASS'
        "BirchRestore=$id"='REVOLUTIONARY_BIRCH_RESTORE_PASS'
        "PatrolSave=$id"='REVOLUTIONARY_PATROL_SAVE_PASS'
        "PatrolRestore=$id"='REVOLUTIONARY_PATROL_RESTORE_PASS'
        "WinterSave=$id"='REVOLUTIONARY_WINTER_SAVE_PASS'
        "WinterRestore=$id"='REVOLUTIONARY_WINTER_RESTORE_PASS'
        "PromiseSave=$id"='REVOLUTIONARY_PROMISE_SAVE_PASS'
        "PromiseRestore=$id"='REVOLUTIONARY_PROMISE_RESTORE_PASS'
        "RidgeSave=$id"='REVOLUTIONARY_RIDGE_SAVE_PASS'
        "RidgeRestore=$id"='REVOLUTIONARY_RIDGE_RESTORE_PASS'
        "OrdersSave=$id"='REVOLUTIONARY_ORDERS_SAVE_PASS'
        "OrdersRestore=$id"='REVOLUTIONARY_ORDERS_RESTORE_PASS'
        "HarvestSave=$id"='REVOLUTIONARY_HARVEST_SAVE_PASS'
        "HarvestRestore=$id"='REVOLUTIONARY_HARVEST_RESTORE_PASS'
        "MillSave=$id"='REVOLUTIONARY_MILL_SAVE_PASS'
        "MillRestore=$id"='REVOLUTIONARY_MILL_RESTORE_PASS'
        "WarSave=$id"='REVOLUTIONARY_WAR_SAVE_PASS'
        "WarRestore=$id"='REVOLUTIONARY_WAR_RESTORE_PASS'
        "YardSave=$id"='REVOLUTIONARY_YARD_SAVE_PASS'
        "YardRestore=$id"='REVOLUTIONARY_YARD_RESTORE_PASS'
        "CallSave=$id"='REVOLUTIONARY_CALL_SAVE_PASS'
        "CallRestore=$id"='REVOLUTIONARY_CALL_RESTORE_PASS'
        "ResidentsSave=$id"='REVOLUTIONARY_RESIDENTS_SAVE_PASS'
        "ResidentsRestore=$id"='REVOLUTIONARY_RESIDENTS_RESTORE_PASS'
        "HomeSave=$id"='REVOLUTIONARY_HOME_SAVE_PASS'
        "HomeRestore=$id"='REVOLUTIONARY_HOME_RESTORE_PASS'
        "WorkSave=$id"='REVOLUTIONARY_SHIFT_SAVE_PASS'
        "WorkRestore=$id"='REVOLUTIONARY_SHIFT_RESTORE_PASS'
    }
    foreach($mode in $checks.Keys) {
        $log="$target/$mode.log"
        $params=@("-$mode",'-NullRHI','-NoSound','-nop4','-NoSaveConfig','-NoSplash','-unattended',
            ('-UserDir="'+$target+'/User"'),('-abslog="'+$log+'"'))
        $job=Start-Process -FilePath $exe -ArgumentList $params -WindowStyle Hidden -WorkingDirectory $root -PassThru
        if (!$job.WaitForExit(120000)) {
            $job.Kill($true)
            $job.WaitForExit()
            throw "Timed out during $mode."
        }
        if ($job.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch $checks[$mode] -Quiet)) {
            throw "Check failed. Inspect $log"
        }
        Select-String -LiteralPath $log -SimpleMatch $checks[$mode] | ForEach-Object { $_.Line }
    }
}
