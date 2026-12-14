param(
    [Parameter(Mandatory=$true)][string]$Compiler,
    [Parameter(Mandatory=$true)][string]$OutputDir
)
# Target a Windows x64 LLVM-MinGW clang++ installation.
$ErrorActionPreference='Stop'
$src=(Resolve-Path (Join-Path $PSScriptRoot '../Revolutionary/Source/Revolutionary')).Path
$cc=(Get-Command $Compiler -CommandType Application).Source
$output=(New-Item -ItemType Directory -Path $OutputDir -ErrorAction Stop).FullName
$options=@('-std=c++17','-O2','-Werror','-Wall','-Wextra','-Wpedantic','-fno-exceptions','-fno-rtti','-I',$src,'-I',"$src/Domain")
$compiled=@()
foreach($path in 'Domain/Village','Interface/FieldDesk','Interface/StoryDesk'){
    $name=Split-Path -Leaf $path
    & $cc @options -c "$src/$path.cpp" -o "$output/$name.o"
    if($LASTEXITCODE){throw "Failed compilation of $name"}
    $compiled+="$output/$name.o"
}
foreach($path in 'war/WarTests','bridge/StoryWar','gamecheck/WarRecovery','gamecheck/Balance','bridge/Council'){
    $name=Split-Path -Leaf $path
    & $cc @options "$PSScriptRoot/$path.cpp" @compiled -static -o "$output/$name.exe"
    if($LASTEXITCODE){throw "Failed link of $name"}
    if($name -ne 'Council'){
        & "$output/$name.exe"
        if($LASTEXITCODE){throw "Failed $name"}
    }
}
Write-Output "Windows campaign ready at $output/Council.exe"
