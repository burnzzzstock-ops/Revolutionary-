#requires -Version 7.0
# Replay only copies of the eight distributed slot pairs. Never open the
# executable without a private user directory or write to the extraction.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [Parameter(Mandatory)][string]$OutputDir,
    [Parameter(Mandatory)][string]$LockPath
)
$ErrorActionPreference='Stop'
$game=(Resolve-Path -LiteralPath $GameDir).Path
$out=[IO.Path]::GetFullPath($OutputDir)
if ((Test-Path -LiteralPath $out) -or $out.StartsWith($game+'\',[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Use a fresh directory outside the game.'
}
$exe=(Resolve-Path -LiteralPath "$game/Revolutionary.exe").Path
$null=New-Item -Path $out -ItemType Directory
& "$PSScriptRoot/../production/Revolutionary/Tools/With-GpuLease.ps1" -LockPath $LockPath -Task {
    $trials=[ordered]@{
        'West Hollow'='Hollow'
        'Sawyer at the Depot'='Depot'
        'The British Hunt'='Hunt'
        'Sawyer at the Fork'='Fork'
        'Sawyer on Patrol'='Patrol'
        'Answer the Rider'='Rider'
        'Hold the Clearing'='Stand'
        'The Field Hospital'='Care'
    }
    foreach ($title in $trials.Keys) {
        $tag=$trials[$title]
        $profile=if ($tag -eq 'Depot') {'SawyerTrial'} else {"$($tag)Trial"}
        foreach ($variant in '', ' 4K Ultra') {
            $launcher=Get-Content -LiteralPath "$game/Try $title$variant.cmd" -Raw
            if (!$launcher.Contains(' -UserDir="%~dp0'+$profile+'" -ResumeTrial -d3d12 ')) {
                throw "Unexpected $title$variant player directory or flags"
            }
            if ($variant -and !$launcher.Contains(' -VillageUltra -fullscreen -ResX=3840 -ResY=2160 ')) {
                throw "Invalid 4K preset for $title"
            }
        }
        $dir="$out/$profile"
        $null=New-Item -Path "$dir/Saved/SaveGames" -ItemType Directory
        $slots='A','B' | ForEach-Object {"Saved/SaveGames/Revolutionary_Workforce_v1_$($_).sav"}
        foreach ($slot in $slots) {
            Copy-Item -LiteralPath "$game/$profile/$slot" -Destination "$dir/$slot"
        }
        $log="$dir/replay.log"
        $flags=@('-ResumeTrial',"-Check$($tag)Start",'-NullRHI','-nosound','-nop4','-NoSaveConfig',
            '-NoSplash','-unattended',('-UserDir="'+$dir+'"'),('-abslog="'+$log+'"'))
        $job=Start-Process -FilePath $exe -WorkingDirectory $game -ArgumentList $flags -WindowStyle Hidden -PassThru
        if (!$job.WaitForExit(120000) -or $job.ExitCode -or
            !(Select-String -LiteralPath $log -SimpleMatch "RV_QUICK_START $tag ok=1" -Quiet)) {
            throw "Check $log"
        }
        foreach ($slot in $slots) {
            if ((Get-FileHash -LiteralPath "$game/$profile/$slot").Hash -ne (Get-FileHash -LiteralPath "$dir/$slot").Hash) {
                throw "Changed checkpoint in $profile"
            }
        }
        Write-Output "PASS $title. Two launcher presets verified. Both saves restored and unchanged."
    }
}
