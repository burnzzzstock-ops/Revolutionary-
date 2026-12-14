#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [Parameter(Mandatory)][string]$PriorTestDir,
    [Parameter(Mandatory)][string]$OutputDir,
    [Parameter(Mandatory)][string]$LockPath
)
# Replay the isolated, known two-slot fixture from a previous Test-Workforce run.
# No production saves are selected. Read-only comparison includes both generations.
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $GameDir).Path
$exe=Join-Path $root 'Revolutionary.exe'
$prior=(Resolve-Path -LiteralPath $PriorTestDir).Path
$target=[IO.Path]::GetFullPath($OutputDir)
foreach($existing in $root,$prior) {
    if ($target.StartsWith($existing+'\',[StringComparison]::OrdinalIgnoreCase)) {throw 'Choose an independent folder.'}
}
if (Test-Path -LiteralPath $target) {throw 'The output directory must be new.'}
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) {throw 'Missing Development bootstrap.'}
$slots=@(Get-ChildItem -LiteralPath "$prior/User/Saved/SaveGames" -File -Filter 'RevShiftTest_*.sav')
if ($slots.Count -ne 2 -or $slots[0].Name -notmatch '^RevShiftTest_([0-9a-f]{32})_[AB]\.sav$') {
    throw 'Expected one test slot pair.'
}
$id=$Matches[1].ToUpperInvariant()
$expected=[ordered]@{}
foreach($which in 'A','B') {
    $name="RevShiftTest_$($id)_$which.sav"
    $source=Get-Item -LiteralPath "$prior/User/Saved/SaveGames/$name"
    if ($source.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint) -or $source.Length -gt 8MB) {
        throw 'Unexpected test file.'
    }
    $expected[$name]=(Get-FileHash -LiteralPath $source.FullName).Hash
}
$dest=New-Item -ItemType Directory -Path "$target/User/Saved/SaveGames" -Force
foreach($name in $expected.Keys) {
    Copy-Item -LiteralPath "$prior/User/Saved/SaveGames/$name" -Destination $dest.FullName
}
& "$PSScriptRoot/../With-GpuLease.ps1" -LockPath $LockPath -Task {
    $log="$target/restore.log"
    $params=@("-WorkRestore=$id",'-NullRHI','-NoSound','-nop4','-NoSaveConfig','-NoSplash','-unattended',
        ('-UserDir="'+$target+'/User"'),('-abslog="'+$log+'"'))
    $job=Start-Process -FilePath $exe -ArgumentList $params -WindowStyle Hidden -WorkingDirectory $root -PassThru
    if (!$job.WaitForExit(120000)) {
        $job.Kill($true)
        $job.WaitForExit()
        throw 'Previous version save test timed out.'
    }
    if ($job.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch 'REVOLUTIONARY_SHIFT_RESTORE_PASS' -Quiet)) {
        throw "Could not restore the previous build's test slots. Inspect $log"
    }
    foreach($name in $expected.Keys) {
        foreach($folder in "$prior/User/Saved/SaveGames",$dest.FullName) {
            if ((Get-FileHash -LiteralPath "$folder/$name").Hash -ne $expected[$name]) {throw 'Unexpected save change.'}
        }
    }
    Write-Output 'PASS previous build. Both generations restored without changing either file.'
}
