#requires -Version 7.0
# Run from any directory. Replays use a fresh disposable folder, never a player profile.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Compiler,
    [Parameter(Mandatory)][string]$OutDir,
    [string]$TrialFolder
)
$ErrorActionPreference='Stop'
$compilerPath=(Get-Command $Compiler -CommandType Application -ErrorAction Stop).Source
$src=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../production/Revolutionary/Source/Revolutionary')).Path
if ($TrialFolder) { $TrialFolder=(Resolve-Path -LiteralPath $TrialFolder).Path }
if ($TrialFolder) { $trial=(Resolve-Path -LiteralPath (Join-Path $TrialFolder 'CouncilTrial/Saved/SaveGames')).Path }
$out=(New-Item -ItemType Directory -Path $OutDir -ErrorAction Stop).FullName
$options=@('-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-Werror','-fno-exceptions','-fno-rtti','-I',$src)
Push-Location -LiteralPath $out
try {
    foreach ($part in 'Domain/Village','Interface/StoryDesk','Interface/FieldDesk') {
        $name=Split-Path -Path $part -Leaf
        & $compilerPath @options -c "$src/$part.cpp" -o "$out/$name.o"
        if ($LASTEXITCODE) {throw "Compilation failed for $name"}
    }
    foreach ($name in 'WarReplay','FarmRoutes','OrdersSeasons','RidgeJourney','WatchPlaytest','BirchPlaytest','WestStarts','TrialReview') {
        if ($name -eq 'TrialReview' -and !$TrialFolder) {continue}
        & $compilerPath @options "$PSScriptRoot/$name.cpp" "$out/Village.o" "$out/StoryDesk.o" "$out/FieldDesk.o" -static -o "$out/$name.exe"
        if ($LASTEXITCODE) {throw "Link failed for $name"}
        if ($name -eq 'WestStarts') {
            & "$out/$name.exe"
            if ($LASTEXITCODE) {throw 'West Hollow trial failed'}
            if ($TrialFolder -and (Test-Path -LiteralPath "$TrialFolder/HollowTrial")) {
                foreach ($profile in 'HollowTrial','SawyerTrial','HuntTrial','ForkTrial','PatrolTrial','RiderTrial','StandTrial','CareTrial') {
                    foreach ($letter in 'A','B') {
                        $slot="$profile/Saved/SaveGames/Revolutionary_Workforce_v1_$letter.sav"
                        if ((Get-FileHash "$out/$slot").Hash -ne (Get-FileHash "$TrialFolder/$slot").Hash) {
                            throw "The released $profile differs from this run. Use a fresh extraction."
                        }
                    }
                }
            }
        } elseif ($name -eq 'TrialReview') {
            $mill=Join-Path $TrialFolder 'MillTrial/Saved/SaveGames'
            $harvest=Join-Path $TrialFolder 'HarvestTrial/Saved/SaveGames'
            $orders=Join-Path $TrialFolder 'OrdersTrial/Saved/SaveGames'
            $ridge=Join-Path $TrialFolder 'RidgeTrial/Saved/SaveGames'
            $promise=Join-Path $TrialFolder 'PromiseTrial/Saved/SaveGames'
            if (Test-Path -LiteralPath $promise -PathType Container) {
                $extra=(New-Item -ItemType Directory -Path "$out/Bonus/FifthTrial/Saved").FullName
                $winter=Join-Path $TrialFolder 'WinterTrial/Saved/SaveGames'
                $replayPaths=@($trial,(Resolve-Path $mill).Path,(Resolve-Path $harvest).Path,(Resolve-Path $orders).Path,(Resolve-Path $ridge).Path,(Resolve-Path $promise).Path,"$extra/SaveGames")
                if (Test-Path -LiteralPath $winter -PathType Container) { $replayPaths += $winter }
                & "$out/$name.exe" @replayPaths
                if ($LASTEXITCODE) {throw "Trial replay failed with code $LASTEXITCODE"}
                $original=Join-Path $TrialFolder 'FifthTrial/Saved/SaveGames'
                if (Test-Path -LiteralPath $original -PathType Container) {
                    foreach ($slot in Get-ChildItem -LiteralPath "$extra/SaveGames" -Filter '*.sav') {
                        $previous=Join-Path $original $slot.Name
                        if ((Get-FileHash -LiteralPath $previous).Hash -ne (Get-FileHash -LiteralPath $slot.FullName).Hash) {
                            throw 'The Fifth Wagon save differs from the original trial. Use a fresh extraction.'
                        }
                    }
                }
                $launcher=[IO.File]::ReadAllText((Join-Path $TrialFolder 'Try The Second Visit.cmd'))
                if ([regex]::Matches($launcher,'PromiseTrial').Count -ne 2) {throw 'Unexpected trial launcher'}
                [IO.File]::WriteAllText("$out/Bonus/Try The Fifth Wagon.cmd",$launcher.Replace('PromiseTrial','FifthTrial'),[Text.Encoding]::ASCII)
                Copy-Item -LiteralPath "$PSScriptRoot/../docs/FIFTH_WAGON.md" -Destination "$out/Bonus/The Fifth Wagon.md"
            } elseif (Test-Path -LiteralPath $ridge -PathType Container) {
                & "$out/$name.exe" $trial (Resolve-Path $mill).Path (Resolve-Path $harvest).Path (Resolve-Path $orders).Path (Resolve-Path $ridge).Path
            } elseif (Test-Path -LiteralPath $orders -PathType Container) {
                & "$out/$name.exe" $trial (Resolve-Path $mill).Path (Resolve-Path $harvest).Path (Resolve-Path $orders).Path
            } elseif (Test-Path -LiteralPath $harvest -PathType Container) {
                & "$out/$name.exe" $trial (Resolve-Path -LiteralPath $mill).Path (Resolve-Path -LiteralPath $harvest).Path
            } elseif (Test-Path -LiteralPath $mill -PathType Container) {
                & "$out/$name.exe" $trial (Resolve-Path -LiteralPath $mill).Path
            } else {
                & "$out/$name.exe" $trial
            }
        } else {
            & "$out/$name.exe"
        }
        if ($LASTEXITCODE) {throw "$name check failed"}
    }
} finally {
    Pop-Location
}
