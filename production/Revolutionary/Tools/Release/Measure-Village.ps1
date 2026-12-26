#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [Parameter(Mandatory)][string]$OutputDir,
    [Parameter(Mandatory)][string]$LockPath,
    [ValidateSet('2160','1440')][string]$Height='2160',
    [switch]$WorkFrames,
    [switch]$TraceFrames,
    [switch]$Ultra,
    [switch]$WestHollow,
    [switch]$ReviewOrders,
    [switch]$RoadContact,
    [switch]$Riders,
    [switch]$HomeFront,
    [switch]$AfterRelief,
    [ValidateSet('Fare','Feed','Haul','Watch','Shelter','Care','Stand','Site','House','Residents','Oath','Trades','Call','Portrait','Yard','Raising','Sawyer','War','Mill','Harvest','Orders','Ridge','Promise','Winter','Patrol','Birch')][string]$Journey
)
# Measure a freshly started chapter in the cooked Development build.
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $GameDir).Path
$exe = Join-Path $root 'Revolutionary/Binaries/Win64/Revolutionary.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) {throw 'Expected the packaged Win64 Development game.'}
$width = if ($Height -eq '2160') {3840} else {2560}
$target = [IO.Path]::GetFullPath($OutputDir)
if ($target -eq $root -or $target.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Select an output folder outside the package.'
}
if (Test-Path -LiteralPath $target) {throw 'Use a new output folder for each measurement.'}
$null = New-Item -ItemType Directory -Path $target
$log = Join-Path $target 'village.log'
$profile = Join-Path $target 'TestUser'
$preset = if ($Ultra) {'Play 4K Ultra.cmd'} elseif ($Height -eq '2160') {'Play 4K.cmd'} else {'Play 1440p.cmd'}
$flags = Get-Content -LiteralPath (Join-Path $PSScriptRoot $preset) -Raw
if ($flags -notmatch '-ExecCmds="([A-Za-z0-9., ]+)"') {throw 'Missing expected quality settings.'}
$mode = if ($WorkFrames) {'-WorkFrames'} else {'-VillageFrame'}
$views = if ($WorkFrames) {@('work-book','timber-yard','delivery','officer')} else {@('overview','village-close','panorama','crossing')}
if ($Journey) {
    if ($WorkFrames) {throw 'Choose one capture sequence at a time.'}
    $mode = "-${Journey}Frames"
    $views = switch($Journey) {
        'Fare' {@('title','fare','harvest','agreement')}
        'Feed' {@('record','shift','household','decline')}
        'Haul' {@('driver','unloading','turn','home')}
        'Watch' {@('bridge-watch','general','patrol','companion')}
        'Shelter' {@('who-comes-home','shelter','relief','returned')}
        'Care' {@('late-shift','injury','refuge','care')}
        'Site' {@('blocked-plot','home-site','builder-cart','footing')}
        'Yard' {@('held-ground','timber-survey','from-stores','stone-feet')}
        'Raising' {@('last-turn','sleepers','raising-bents','timber-shed')}
        'Sawyer' {@('yard-register','first-boards','relief-hand','back-on-shift')}
        'Call' {@('a-call-home','homeward','cover-shift','home-again')}
        'Portrait' {@('enoch','beside-the-furrows','taking-over','family-history')}
        'Trades' {@('on-the-road','furrows','shavings','at-the-bench')}
        'Birch' {@('birch','ambush','prize','lodge')}
        'Patrol' {@('muster','fieldworks','sight','volley')}
        'Winter' {@('ruth-request','westbound','missed-share','winter-share')}
        'Promise' {@('return-visit','household-offer','backing','signed-accord')}
        'Ridge' {@('ridge-march','reed-accord','road-crew','orchard-square')}
        'Orders' {@('grain-orders','mill-relief','freight-road','home-receipt')}
        'Harvest' {@('farm-survey','farm-raising','august-field','grain-cart')}
        'Mill' {@('mill-road','mill-approach','mill-square','return-account')}
        'War' {@('war-council','sixth-wagon','crown-victory','independence')}
        'Oath' {@('enlisted','rank-and-file','march-east','brook-column')}
        'Residents' {@('at-the-door','new-neighbors','first-shift','in-service')}
        'House' {@('timber-run','foundation','raising','new-home')}
        'Stand' {@('approach','lieutenant','hold','withdrawal')}
    }
}
$options = @($mode,'-d3d12','-RenderOffscreen','-windowed',"-ResX=$width","-ResY=$Height",
    '-ForceRes','-NoSaveConfig','-NoSplash','-nop4','-nosound','-unattended','-NoVSync','-NoLoadingScreen',
    ('-ExecCmds="t.IdleWhenNotForeground 0,'+$Matches[1]+'"'),('-UserDir="'+$profile+'"'),('-abslog="'+$log+'"'))
if ($WestHollow) {
    if ($Journey -ne 'Birch') {throw 'Select the Birch journey for West Hollow.'}
    $options += '-WestHollow'
}
if ($HomeFront) {
    if ($Journey -ne 'Birch' -or $ReviewOrders -or $RoadContact -or $WestHollow -or $Riders -or $AfterRelief) {
        throw 'Choose Birch and HomeFront only.'
    }
    $options += '-HomeFront'
}
if ($AfterRelief -and !$Riders) {throw 'Use Riders to view the arrival.'}
if ($Riders) {
    if ($Journey -ne 'Birch' -or $ReviewOrders -or $RoadContact -or $WestHollow) {throw 'Choose Birch and Riders only.'}
    $options += '-Riders'
    if ($AfterRelief) { $options += '-AfterRelief' }
}
if ($RoadContact) {
    if ($Journey -ne 'Birch' -or $ReviewOrders) { throw 'Use Birch without ReviewOrders for a road battle.' }
    $options += '-RoadContact'
}
if ($ReviewOrders) {
    if (!$WestHollow) {throw 'Use West Hollow to review the independent command.'}
    $options += '-ReviewOrders'
}
if ($Ultra) { $options += '-VillageUltra' }
if ($TraceFrames) {
    # Separate diagnostic run. Instrumentation affects frame times.
    $trace = Join-Path $target 'playback.utrace'
    $options += @('-trace=frame,cpu,gpu,bookmark', ('-tracefile="'+$trace+'"'))
}
& "$PSScriptRoot/../With-GpuLease.ps1" -LockPath $LockPath -Task {
    $launch = Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory $root -WindowStyle Hidden -PassThru
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $peak = 0L
    $nextCheck = 0
    $gpu = Get-Command nvidia-smi -ErrorAction SilentlyContinue
    $samples = [Collections.Generic.List[string]]::new()
    $samples.Add('elapsed_ms,used_mib,gpu_busy_percent')
    while (!$launch.WaitForExit(500)) {
        if ($watch.Elapsed.TotalSeconds -gt 360) {
            $launch.Kill($true)
            $launch.WaitForExit()
            throw 'Frame test exceeded six minutes.'
        }
        $launch.Refresh()
        $peak = [Math]::Max($peak,$launch.PeakWorkingSet64)
        if ($gpu -and $watch.ElapsedMilliseconds -ge $nextCheck) {
            $sample = & $gpu.Source --id=0 --query-gpu=memory.used,utilization.gpu --format=csv,noheader,nounits
            if ($LASTEXITCODE -eq 0) { $samples.Add("$($watch.ElapsedMilliseconds),$sample") }
            $nextCheck = $watch.ElapsedMilliseconds + 2500
        }
    }
    if ($launch.ExitCode -ne 0) {throw "Game returned $($launch.ExitCode). See $log"}
    $lines = Get-Content -LiteralPath $log
    if ($Ultra -and !($lines -match 'RV_ULTRA cascades=5 contact_cm=18 shadow=4 csm=4096 screen=100')) {
        throw 'Ultra settings did not apply.'
    }
    $brook = $Journey -in @('Shelter','Care','Stand')
    $construction = $Journey -in @('Site','House')
    if (!($lines -match 'RV_CROPS mesh=SM_RV_Greens count=[1-9]\d+')) {throw 'Field planting missing.'}
    $yard = $Journey -in @('Yard','Raising','Sawyer')
    if ($yard) {
        $rows=@($lines -match 'RV_YARD view=')
        if ($rows.Count -ne 4) {throw 'Missing timber yard samples.'}
        $phases=switch($Journey) {
            'Yard' {-1,-1,0,1}
            'Raising' {0,1,2,-1}
            'Sawyer' {-1,-1,-1,-1}
        }
        for ($i=0;$i -lt 4;++$i) {
            if ($rows[$i] -notmatch "view=$i tick=(\d+) phase=$($phases[$i]) survey=(-?\d+) lots=(\d+) id=(\d+) present=(\d+) ok=1") {
                throw "Invalid site or worker at $i"
            }
            $tick=[int]$Matches[1]
            if ($Journey -eq 'Sawyer') {
                $expected=if ($i -eq 2){75}else{73}
                if ([int]$Matches[4] -ne $expected -or $Matches[5] -ne '1' -or $Matches[3] -ne '8') {
                    throw 'A named resident or workplace changed.'
                }
            }
            if ($Journey -eq 'Yard' -and $i -lt 2 -and ([int]$Matches[2] -ne $i -or $tick)) {
                throw 'Survey state or preview clock changed.'
            }
            if ($Journey -eq 'Raising' -and $i -gt 0 -and $tick -le $prior) { throw 'Construction did not advance.' }
            $prior=$tick
        }
        if ($Journey -eq 'Raising' -and (!($lines -match 'RV_YARD_MESH model=SM_RV_YardFrame x=27.0 y=-14.0') -or
                !($lines -match 'RV_YARD_MESH model=SM_RV_TimberYard x=27.0 y=-14.0'))) {throw 'Yard mesh fallback.'}
        if ($Journey -ne 'Sawyer' -and !($lines -match 'RV_HANDCART bed=SM_Handcart_Bed load=SM_Handcart_Load wheel=SM_Handcart_Wheel wheels=2')) {
            throw 'Yard construction cart not imported.'
        }
    }
    if ($Journey -in @('Call','Portrait')) {
        $rows = @($lines -match 'RV_CALL view=')
        if ($rows.Count -ne 4) { throw 'Family sequence missing.' }
        $expected = if ($Journey -eq 'Call') {1,2,3,5} else {1,1,3,5}
        for ($i=0;$i -lt 4;$i++) {
            if ($rows[$i] -notmatch "view=$i tick=(\d+) worker=([1-9]\d*) relative=([1-9]\d*) cover=(\d+) phase=$($expected[$i]) focus=(\d+) farm=(\d+) active=(\d+) ok=1") {
                throw "Family journey failed at $i"
            }
            if (!$i) {$id=$Matches[2];$other=$Matches[3]}
            if ($Matches[2] -ne $id -or $Matches[3] -ne $other -or $id -eq $other) { throw 'Household changed.' }
            if ($i -eq 2) {
                $paid=$Matches[4]
                if ($paid -in @('0',$id,$other) -or $Matches[5] -ne $paid -or $Matches[7] -ne '1') { throw 'Cover missing.' }
            }
            if ($i -eq 3 -and ($Matches[4] -ne $paid -or $Matches[5] -ne $id -or $Matches[6] -ne '3')) { throw 'Worker failed to return.' }
        }
    }
    if ($Journey -eq 'Trades') {
        $rows = @($lines -match 'RV_TRADE view=')
        if ($rows.Count -ne 4) {throw 'Expected four shift samples.'}
        $lots = @(0,0,2,3)
        for ($i=0;$i -lt 4;$i++) {
            if ($rows[$i] -notmatch "view=$i id=(\d+) lot=$($lots[$i]) assigned=(\d+) present=(\d+) road=(\d+) active=(\d+) tick=(\d+) ok=1") {
                throw "Invalid live shift evidence at $i"
            }
            if (!$i) {$person=$Matches[1]}
            if ($person -ne $Matches[1] -or [int]$Matches[2] -ne ([int]$Matches[3]+[int]$Matches[4]) -or
                [int]$Matches[4] -ne [int](!$i) -or [int]$Matches[5] -ne [int]($i -gt 0)) {throw "Wrong arrival at $i"}
        }
    }
    if ($Journey -eq 'Birch' -and @($lines -match 'RV_BIRCH view=.*ok=1').Count -ne 4) {
        throw 'Missing Birch Road evidence.'
    }
    if ($HomeFront) {
        foreach ($view in 0..3) {
            if (@($lines -match "RV_BIRCH view=$view home=1 .*ok=1").Count -ne 1) {
                throw "Missing HomeFront evidence at view $view."
            }
        }
    }
    if ($Journey -eq 'Patrol' -and @($lines -match 'RV_PATROL view=.*ok=1').Count -ne 4) {
        throw 'Missing patrol evidence.'
    }
    if ($Journey -eq 'Winter') {
        $winter=@($lines -match 'RV_WINTER view=')
        if ($winter.Count -ne 4 -or $winter[0] -notmatch 'view=0 .*loyalty=81 .*ok=1' -or
            $winter[1] -notmatch 'view=1 .*visible=1 .*ok=1' -or
            $winter[2] -notmatch 'view=2 .*loyalty=75 .*ok=1' -or
            $winter[3] -notmatch 'view=3 .*loyalty=78 .*ok=1') {
            throw 'The winter share, diversion, missed promise or late delivery was missing.'
        }
    }
    if ($Journey -eq 'Promise') {
        $appeal=@($lines -match 'RV_PROMISE view=')
        if ($appeal.Count -ne 4 -or $appeal[0] -notmatch 'view=0 .*attempts=0 .*ok=1' -or
            $appeal[1] -notmatch 'view=1 .*attempts=0 .*ok=1' -or
            $appeal[2] -notmatch 'view=2 .*attempts=1 .*trades=0 .*ok=1' -or
            $appeal[3] -notmatch 'view=3 .*attempts=2 .*trades=1 .*ok=1') {
            throw 'The household meeting, refusal, backing or completed receipt was missing.'
        }
    }
    if ($Journey -in @('Ridge','Promise')) {
        if ($lines -match 'Please fix material usage flag InstancedStaticMeshes' -or
            !($lines -match 'RV_ORCHARD_STAGE ground=[1-9][0-9]* lane=[1-9][0-9]* .*buildings=5 orchard_trees=9')) {
            throw 'Orchard terrain geometry or instanced material is unavailable.'
        }
    }
    if ($Journey -eq 'Ridge') {
        $ridge=@($lines -match 'RV_RIDGE view=')
        if ($ridge.Count -ne 4 -or $ridge[0] -notmatch 'view=0 .*ok=1' -or
            $ridge[1] -notmatch 'view=1 .*closed=1 .*choice=0 .*ok=1' -or
            $ridge[2] -notmatch 'view=2 .*closed=1 .*choice=2 .*ok=1' -or
            $ridge[3] -notmatch 'view=3 .*closed=0 .*choice=2 .*ok=1') {
            throw 'The march, household agreement, crew or reopened road was missing.'
        }
    }
    if ($Journey -eq 'Orders') {
        $orders=@($lines -match 'RV_ORDERS view=')
        if ($orders.Count -ne 4 -or $orders[0] -notmatch 'view=0 .*receipts=0 .*ok=1' -or
            $orders[1] -notmatch 'view=1 .*visible=1 .*ok=1' -or
            $orders[2] -notmatch 'view=2 .*visible=1 cargo=[1-9][0-9]* .*ok=1' -or
            $orders[3] -notmatch 'view=3 .*cargo=0 home=[1-9][0-9]* .*ok=1') {
            throw 'The active order, relief, movement or home receipt was missing.'
        }
    }
    if ($Journey -eq 'Harvest') {
        $harvest = @($lines -match 'RV_HARVEST view=')
        if ($harvest.Count -ne 4 -or $harvest[0] -notmatch 'view=0 .*stage=0 .*ok=1' -or
            $harvest[1] -notmatch 'view=1 .*stage=1 month=0 hands=2 .*ok=1' -or
            $harvest[2] -notmatch 'view=2 .*crops=[1-9][0-9]* stage=2 month=3 hands=3 .*ok=1' -or
            $harvest[3] -notmatch 'view=3 .*crops=0 stage=2 month=4 .*yield=36 bin=24 cart=12 ok=1') {
            throw 'The farm must progress from surveyed ground through construction and growth to a loaded cart.'
        }
    }
    if ($Journey -eq 'Mill') {
        $journeys = @($lines -match 'RV_MILL view=')
        if($journeys.Count -ne 4 -or $journeys[0] -notmatch 'view=0 .*loads=3 trades=0 returns=0 ok=1' -or
           $journeys[1] -notmatch 'view=1 .*officer=1 .*loads=3 trades=0 returns=0 ok=1' -or
           $journeys[2] -notmatch 'view=2 .*loads=3 trades=1 returns=0 ok=1' -or
           $journeys[3] -notmatch 'view=3 .*loads=0 trades=1 returns=1 ok=1') {
           throw 'Mill journey missing a delivery, return or possessed walk.'
        }
    }
    if ($Journey -eq 'War') {
        $states = @($lines -match 'RV_WAR view=')
        if ($states.Count -ne 4) {throw 'Missing council checks.'}
        $expected = @('month=0 outcome=0 control=76 food=276 funds=143 cargo=0',
            'month=20 outcome=0 control=\d+ food=36 funds=23 cargo=1',
            'month=96 outcome=2 control=49 food=76 funds=43 cargo=0',
            'month=96 outcome=1 control=64 food=36 funds=23 cargo=0')
        for ($i=0;$i -lt 4;$i++) {
            if ($states[$i] -notmatch "view=$i tick=(\d+) $($expected[$i]) commander=2 ok=1") {throw "Unexpected council result at $i"}
            if ($i -eq 0) { $heldTick=$Matches[1] }
            if ($Matches[1] -ne $heldTick) {throw 'Village clock moved while choosing.'}
        }
    }
    if ($Journey -eq 'Oath') {
        $states = @($lines -match 'RV_OATH view=')
        if ($states.Count -ne 4) {throw 'Missing volunteer checks.'}
        $previous=-1
        for ($i=0;$i -lt 4;$i++) {
            if ($states[$i] -notmatch "view=$i tick=(\d+) resident=73 member=25 hands=75 count=25 .* ok=1" -or
                [int]$Matches[1] -le $previous) {throw "Service transfer failed at $i"}
            $previous=[int]$Matches[1]
        }
    }
    if ($Journey -eq 'Residents') {
        $states = @($lines -match 'RV_RESIDENTS view=')
        if ($states.Count -ne 4) {throw 'Missing resident evidence.'}
        for ($i=0;$i -lt 4;$i++) {
            if ($states[$i] -notmatch "view=$i id=([1-9]\d*) .* ok=1") {throw "Household mismatch at $i"}
            if (!$i) { $civilian = $Matches[1] }
            if ($Matches[1] -ne $civilian) {throw 'Civilian changed between shots.'}
        }
        if ($states[2] -notmatch 'tag=1 ' -or $states[3] -notmatch 'member=[1-9]\d* ') {throw 'Missing identity or enlistment.'}
    }
    if ($construction) {
        $states = @($lines -match 'RV_HOME view=')
        if ($states.Count -ne 4) { throw 'Missing house state.' }
        for ($i=0;$i -lt 4;$i++) {
            $phase = if ($Journey -eq 'Site') { $i-2 } else { $i }
            if ($states[$i] -notmatch "view=$i tick=\d+ phase=$phase .* ok=1") {throw "Missing construction phase $phase"}
        }
        if (!($lines -match 'RV_HANDCART bed=SM_Handcart_Bed load=SM_Handcart_Load wheel=SM_Handcart_Wheel wheels=2')) {
            throw 'Handcart mesh or axle missing.'
        }
        if (!($lines -match 'RV_SCAFFOLD phase=1 kit=1 mesh=SM_TimberDwelling_Foundation') -or
            ($Journey -eq 'House' -and !($lines -match 'RV_SCAFFOLD phase=2 kit=1 mesh=SM_TimberDwelling_Frame'))) {
            throw 'Construction mesh fallback detected.'
        }
    }
    if ($brook) {
        $states = @($lines -match 'RV_BROOK view=')
        if ($states.Count -ne 4) {throw 'Missing household evidence.'}
        $duties = switch($Journey) {
            'Shelter' { 0,1,1,4 }
            'Care' { 2,3,3,3 }
            'Stand' { 2,2,2,6 }
        }
        for($i=0;$i -lt 4;$i++) {
            if($states[$i] -notmatch "view=$i tick=\d+ duty=$($duties[$i]) ") {throw "Incorrect worker state for $Journey/$i"}
        }
        if($Journey -eq 'Stand' -and ($states[1] -notmatch 'officer=1 ' -or $states[3] -notmatch 'held=[1-9]\d* officer=0 ')) {
            throw 'Missing officer view or victory.'
        }
    }
    if (!($lines -match 'RV_SURFACES_READY count=3') -or !($lines -match 'RV_WOODLAND_READY instances=') -or
        @($lines -match 'RV_PLANTED kind=').Count -ne 7 -or
        !($lines -match 'RV_CAMPAIGN_IMAGES count=8') -or
        !($lines -match 'RV_YARD_MESH model=SM_RV_TimberYard .*material=M_RV_TimberYard lods=2') -or
        !($lines -match 'RV_TILLED material=M_RV_Furrow plots=2') -or
        !($lines -match 'RV_DAYLIGHT spring=1 hemisphere=warm capture=once') -or
        !($lines -match 'RV_PORTRAIT skin=SK_RV_EnochPike lods=2 bones=22') -or
        !($lines -match 'RV_PORTRAIT skin=SK_RV_ReubenFiske lods=2 bones=22') -or
        !($lines -match 'RV_CIVILIAN skin=SK_RV_Civilian lods=2 bones=22') -or !($lines -match 'RV_TEAMSTER_READY seats=1') -or
        ($Journey -and $Journey -notin @('Birch','Patrol','Winter','Promise','Ridge','Orders','Harvest','War','Mill','Residents','Oath','Trades','Call','Portrait') -and !$yard -and !$brook -and !$construction -and @($lines -match 'RV_JOURNEY view=').Count -ne 4) -or
        ($Journey -eq 'Watch' -and @($lines -match 'RV_PATROL members=7 commander=8 ').Count -ne 2) -or
        ($Journey -eq 'Fare' -and !($lines -match 'RV_JOURNEY view=3 fare=1 jonas=0 bonus=50 .*leader=8 reply=2')) -or
        ($Journey -eq 'Feed' -and !($lines -match 'RV_JOURNEY view=3 fare=2 jonas=2 bonus=40 .*leader=8 reply=3')) -or
        ($WorkFrames -and (!($lines -match 'RV_WORKER_MARKER id=3 plot=3') -or !($lines -match 'RV_WORKER_CAPTURE id=3 plot=3')))) {
        throw "Missing village art, household decision or worker marker. See $log"
    }
    if (!($lines -match 'REVOLUTIONARY_FRAME_PASS count=4 ') -or
        !($lines -match 'r.ScreenPercentage = "100"') -or !($lines -match 'r.DynamicRes.OperationMode = "0"')) {
        throw "Frame or resolution check failed. See $log"
    }
    $results = foreach ($i in 0..3) {
        $name = $views[$i]
        $frame = @($lines -match "REVOLUTIONARY_FRAME_WRITTEN index=$i width=$width height=$Height ")
        $timing = @($lines -match "REVOLUTIONARY_FRAME_TIMING view=$i ")
        if ($frame.Count -ne 1 -or $timing.Count -ne 1) {throw "Missing result for $name"}
        $copy = @(Get-ChildItem -LiteralPath "$profile/Saved/VillageFrames" -Recurse -Filter "$name.png" -File)
        if ($copy.Count -ne 1) {throw "Missing $name.png"}
        $record = [ordered]@{view=$name; width=$width; height=[int]$Height; sha256=(Get-FileHash -LiteralPath $copy[0].FullName).Hash}
        foreach ($pair in [regex]::Matches($timing[0],'\b(samples|mean_ms|p50_ms|p95_ms|p99_ms|max_ms|fps)=([\d.]+)')) {
            $record[$pair.Groups[1].Value] = [double]::Parse($pair.Groups[2].Value,[Globalization.CultureInfo]::InvariantCulture)
        }
        if ($record.Count -ne 11 -or $record.samples -lt 96 -or $record.fps -le 0 -or $record.samples/$record.fps -lt 4.99) {throw 'Truncated timing sample.'}
        [pscustomobject]$record
    }
    $results | Export-Csv -LiteralPath "$target/timing.csv"
    if ($samples.Count -gt 1) { $samples | Set-Content -LiteralPath "$target/device.csv" -Encoding ascii }
    $peak | Set-Content -LiteralPath "$target/working-set-bytes.txt" -Encoding ascii
    $results | Format-Table view,width,height,samples,mean_ms,p50_ms,p95_ms,p99_ms,max_ms,fps
    Write-Output ("Peak game working set {0:N1} MiB" -f ($peak/1MB))
    if ($TraceFrames -and (!(Test-Path -LiteralPath $trace) -or (Get-Item -LiteralPath $trace).Length -lt 1024)) {
        throw 'Requested Unreal Insights trace missing or incomplete.'
    }
    Write-Output "Captures saved under $profile/Saved/VillageFrames"
}
