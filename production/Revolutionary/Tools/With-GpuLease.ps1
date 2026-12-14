param(
    [Parameter(Mandatory)][string]$LockPath,
    [Parameter(Mandatory)][scriptblock]$Task
)
$ErrorActionPreference='Stop'
$path=[IO.Path]::GetFullPath($LockPath)
$lease=[IO.FileStream]::new($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read,4096,[IO.FileOptions]::DeleteOnClose)
try {
    $data=[Text.Encoding]::UTF8.GetBytes((@{pid=$PID; owner='unreal-production'; started=[DateTime]::UtcNow.ToString('o')} | ConvertTo-Json -Compress))
    $lease.Write($data,0,$data.Length)
    $lease.Flush()
    & $Task
} finally { $lease.Dispose() }
