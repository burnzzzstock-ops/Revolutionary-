[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string] $Compiler,
    [Parameter(Mandatory=$true)][string] $Output,
    [string] $Kit,
    [string] $Audio,
    [string] $Python='python',
    [string] $Refuge,
    [string] $Module = (Join-Path $PSScriptRoot '..\Source\Revolutionary')
)
$ErrorActionPreference = 'Stop'
$cc = (Get-Command -Name $Compiler -CommandType Application).Source
$target = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if ([IO.Path]::GetExtension($target) -ne '.exe') { throw 'Output must be a Windows .exe path.' }
$generated = Join-Path $PSScriptRoot 'Generated'
$null = New-Item -Type Directory -Force -Path $generated,([IO.Path]::GetDirectoryName($target))
$windres = Join-Path (Split-Path $cc -Parent) 'windres.exe'
$paintings = @()
$number = 501
foreach ($file in 'alder_brook.jpg','company_portraits_sheet.jpg','company_13_24.jpg') {
    $picture = (Get-Item -LiteralPath (Join-Path $PSScriptRoot "..\Campaign\$file")).FullName
    $paintings += ('{0} RCDATA "{1}"' -f $number,$picture.Replace('\','/'))
    $number++
}
if (-not $Refuge) {
    $Refuge = Join-Path $PSScriptRoot '..\Campaign\refuge.jpg'
    if (-not (Test-Path -LiteralPath $Refuge)) { $Refuge=Join-Path $PSScriptRoot '..\..\..\prototype\data\refuge.jpg' }
}
$picture=(Get-Item -LiteralPath $Refuge).FullName
$paintings += ('504 RCDATA "{0}"' -f $picture.Replace('\','/'))
$artFile = Join-Path $generated 'Story.rc'
$artObject = Join-Path $generated 'Story.o'
[IO.File]::WriteAllLines($artFile,[string[]]$paintings,[Text.UTF8Encoding]::new($false))
& $windres -i $artFile -O coff -o $artObject
if ($LASTEXITCODE -ne 0) { throw 'Story image resource compilation failed.' }
$assets = @($artObject,'-lole32','-lwindowscodecs','-luuid')
$flags = @('-std=c++17','-Wall','-Wextra','-mwindows','-O2','-static')
if ($Kit) {
    $manifest = (Get-Item -LiteralPath $Kit).FullName
    $tag = (Get-FileHash -LiteralPath $manifest).Hash.Substring(0,16)
    $converter = (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot '..\ArtPipeline\preview_kit.py')).Hash.Substring(0,12)
    $folder = Join-Path $generated "Art-$tag-$converter"
    & $Python -B (Join-Path $PSScriptRoot '..\ArtPipeline\preview_kit.py') $manifest (Join-Path $folder 'Kit.h')
    if ($LASTEXITCODE -ne 0) { throw "Alder Brook conversion failed ($LASTEXITCODE)." }
    $flags += @('-DPREVIEW_KIT=1','-I',$folder)
} else { $flags += '-DPREVIEW_BLOCKOUT=1' }
if ($Audio) {
    $windres = Join-Path (Split-Path $cc -Parent) 'windres.exe'
    $source = (Get-Item -LiteralPath $Audio).FullName
    $bank = Get-Content -LiteralPath (Join-Path $source '..\bank.json') -Raw | ConvertFrom-Json
    if ($bank.rate -ne 48000 -or $bank.version -ne 1) { throw 'Unsupported audio manifest.' }
    $files = @()
    $groups = @{Village=1101;Wagon=1102;StepDirt=1111;StepBoard=1121}
    foreach ($group in 'Village','Wagon','StepDirt','StepBoard') {
        $n = if ($group.StartsWith('Step')) {5} else {1}
        for ($i=1; $i -le $n; $i++) {
            $name = 'SW_RV_{0}_{1:00}' -f $group,$i
            $row = @($bank.waves | Where-Object { $_.name -eq $name })
            $wave = Join-Path $source "$name.wav"
            if ($row.Count -ne 1 -or (Get-FileHash -LiteralPath $wave).Hash -ne $row[0].sha256) { throw "Audio checksum mismatch on $name." }
            $files += ('{0} RCDATA "{1}"' -f ($groups[$group]+$i-1),$wave.Replace('\','/'))
        }
    }
    $rc = Join-Path $generated 'Sound.rc'
    $resource = Join-Path $generated 'Sound.o'
    [IO.File]::WriteAllLines($rc,[string[]]$files,[Text.UTF8Encoding]::new($false))
    & $windres -i $rc -O coff -o $resource
    if ($LASTEXITCODE -ne 0) { throw "Audio resource compilation failed ($LASTEXITCODE)." }
    $flags += '-DPREVIEW_AUDIO=1'
    $assets += @($resource,'-lwinmm')
    Write-Output "Embedded $($files.Count) verified PCM files."
}
$hostFile = Join-Path $PSScriptRoot 'Preview.cpp'
$simulation = Join-Path $Module 'Domain\Village.cpp'
& $cc @flags -I $Module $hostFile $simulation @assets -lopengl32 -lgdi32 -luser32 -o $target
if ($LASTEXITCODE -ne 0) { throw "Windows preview build failed ($LASTEXITCODE)." }
Get-FileHash -LiteralPath $target
