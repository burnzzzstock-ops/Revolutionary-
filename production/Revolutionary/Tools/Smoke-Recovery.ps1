[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Exe,
    [Parameter(Mandatory)][string]$Evidence,
    [Parameter(Mandatory)][string]$LockPath
)
$ErrorActionPreference='Stop'
$target=(Resolve-Path -LiteralPath $Exe).Path
$folder=(New-Item -ItemType Directory -Path $Evidence -Force).FullName
& "$PSScriptRoot/With-GpuLease.ps1" -LockPath $LockPath -Task {
    $started=Get-Date
    $process=Start-Process -FilePath $target -ArgumentList '--smoke-recovery' -WorkingDirectory $folder -WindowStyle Hidden -PassThru
    if(!$process.WaitForExit(75000)){$process.Kill();throw 'Recovery smoke timed out.'}
    if($process.ExitCode){throw "Recovery smoke exit $($process.ExitCode)"}
    $names='title','command','petition','roster','stationary','officer','defense','commission','reply','ledger','recovery-opening','recovery-withdrawal','recovery-camp','recovery-return','recovery-repairs','recovery-shortfall'
    foreach($name in $names){
        $file=Get-Item -LiteralPath (Join-Path $folder "$name.bmp")
        $bytes=[IO.File]::ReadAllBytes($file.FullName)
        if($file.LastWriteTime -lt $started -or $bytes.Length -ne 4320054 -or [BitConverter]::ToInt32($bytes,18) -ne 1600 -or [BitConverter]::ToInt32($bytes,22) -ne 900){throw "Invalid or stale capture $name"}
    }
    "PASS | Recovery Win32/OpenGL smoke | 16 actual 1600x900 buffers | SHA256 $((Get-FileHash -LiteralPath $target).Hash)"
}
