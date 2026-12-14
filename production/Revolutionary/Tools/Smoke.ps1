param(
    [Parameter(Mandatory)][string]$Exe,
    [Parameter(Mandatory)][string]$Evidence,
    [Parameter(Mandatory)][string]$LockPath
)
$ErrorActionPreference='Stop'
$target=(Resolve-Path -LiteralPath $Exe).Path
$folder=(New-Item -ItemType Directory -Path $Evidence -Force).FullName
& "$PSScriptRoot/With-GpuLease.ps1" -LockPath $LockPath -Task {
    $start=Get-Date
    $proc=Start-Process -FilePath $target -WorkingDirectory $folder -ArgumentList '--smoke' -PassThru -WindowStyle Hidden
    if (!$proc.WaitForExit(75000)) {
        $proc.Kill()
        throw 'Preview timed out'
    }
    if($proc.ExitCode -ne 0) {throw "Preview smoke exit $($proc.ExitCode)"}
    foreach($name in 'title.bmp','command.bmp','petition.bmp','roster.bmp','stationary.bmp','officer.bmp','defense.bmp','commission.bmp','reply.bmp','ledger.bmp') {
        $image=Get-Item (Join-Path $folder $name)
        if($image.LastWriteTime -lt $start -or $image.Length -lt 10000) {throw "Missing capture $name"}
    }
    Write-Output "PASS | Win32 OpenGL preview smoke and captures | SHA256 $((Get-FileHash $target).Hash)"
}
