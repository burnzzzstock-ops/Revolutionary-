# Revolutionary 0.29 development | Hold the Clearing

[Field stores](Source/Revolutionary/Domain/FieldStores.inl) link the [counterattack](Source/Revolutionary/Domain/Counterattack.h), return to the depot and [household visit](Source/Revolutionary/Domain/Aftercare.h). The [BROOK-1 wrapper](Source/Revolutionary/Domain/HomeJournal.inl) contains the intact patrol chapter, care timer, cashable chests and fighting state. Delivering is atomic with the scout roll call. The other men on Sawyer's roster stay under his command.

Use **-Journey Birch -HomeFront** with Measure-Village.ps1 for the choice, volley, request and hospital. [Homecoming](Tests/Homecoming.cpp) exercises the playable sequence. See the [guide](PLAY-WINDOWS.md) for the two new trial profiles.

## A Rider for Alder Brook

[Patrol simulation](Source/Revolutionary/Domain/Ranging.h) and [mounted dispatches](Source/Revolutionary/Domain/Relief.h) advance in the same Story loop as the village. The [rider journal](Source/Revolutionary/Domain/RiderJournal.inl) wraps an older chapter only once the first independent march begins. The wrapper preserves the current route, battle, mounted volunteer, relief column, decision and rescue order. The previous fork fight can finish before autonomous service starts.

Use **-Journey Birch -Riders** with Measure-Village.ps1 to capture the march, mounted messenger, decision and column. Add **-AfterRelief** to see the last view at the fighting line. The [play guide](PLAY-WINDOWS.md) covers the command keys and separate Windows saves. Independent movement is local to Alder Brook.

## The British Hunt

On the return trip, **C** turns to the nearest redcoat. Cover Sawyer with **V** on a later outing or pass by and let his company fight on. The hunts and the independent patrol use separate combat records. Saves with those records use **ALDER11 BIRCH-2**. The reader accepts **BIRCH-1** and leaves earlier trips unchanged until they take new plunder or meet Sawyer.

Use **-Journey Birch -RoadContact** in the measurement tool to capture both sides of the pursuit, Sawyer's first volley and a supporting volley. Add **-WestHollow** for the western fork.

Select **1** or **2** on the roll for Birch Bend or West Hollow. Keep the two officers close in cover for the faster opening reload. Answer the petition with **7**, **8** or **9** at the depot, then review Daniel's company with **M** if he volunteers. [The trial generator](../../tools/WestStarts.cpp) creates six optional starting points. Run [the replay suite](../../tools/Test-WarReplay.ps1) into a fresh directory and pass that directory to [the assembler](../../tools/assemble_playtest.py) with the `--shortcuts` option.

The packaged game supports `-BirchFrames -WestHollow` for an alternate camera sequence. Use `-PriorBirch` only to replay the 0.25 or 0.26.1 smoke pair through the new simulation. Standard current-build replays require identical saved states for both generations.

Use **Try Birch Road.cmd**, the **H** title option, or **B** during an idle Long Watch. The route starts at the depot and reaches the northern track behind the village. **F** follows the marked path. **H** holds the party. See [the Windows guide](PLAY-WINDOWS.md) for commands and delivery rules.

Run **Tools/Release/Measure-Village.ps1 -Journey Birch** for the wooded approach, volley, return and lodge views. **Tools/Release/Test-Workforce.ps1** replays a hidden party and a loaded wagon across separate processes. The tests use fresh profiles.

## The Long Watch

Press **P** at the title or use **F6** in a quiet village. The player can follow the ferryman's trail, place defences and answer successive patrols on the same crossing. Use **Tools/Release/Measure-Village.ps1 -Journey Patrol** for four rendered views. **Tools/Release/Test-Workforce.ps1** replays an officer's shot, reload and volley across two generations. See [PLAY-WINDOWS.md](PLAY-WINDOWS.md) for the controls.

## A Winter Share

Open **9, O, P** in September after a sponsored Orchard delivery and a Mill harvest. The same standing freight trips feed the winter account. The first export or the November deadline can break a signed promise. A subsequent delivery repairs part of the relationship. Declining keeps current standing orders. Saves remain in their earlier format until a choice creates ALDER9 around the existing ALDER8 story. Use **Tools/Release/Measure-Village.ps1 -Journey Winter** for the request, westbound cart, missed share and late receipt.

## The Second Visit

The ridge agreement, missed meals and a chosen sponsor decide the follow-up exchange. Use **0, P** at the ridge after unloading the first return at home. The ALDER8 journal wraps ALDER7 only once the meeting opens. The general's consent uses current force needs and keeps the existing field order. Use **Tools/Release/Measure-Village.ps1 -Journey Promise** for the approach, first offer, refusal and receipt.

Press **0** in command view. At the home square, **Enter** loads four timber and twelve funds. **E** sends the company to the ridge. The [player guide](PLAY-WINDOWS.md) covers the eight Windows trials, including a choice on arrival and a repair in progress.

Orchard movement keeps individual world positions on the adjoining road. The existing Village journal advances to version 12 when the route needs it. The ALDER7 envelope holds the Orchard household economy and the existing story record. A player can still travel to the ridge without a manifest. The road closes only on a provisioned meeting. The company carries the loads. The Mill cart stays on its established routes.

Use **Tools/Release/Measure-Village.ps1 -Journey Ridge** to follow the company up the hill, open the agreement, watch the crew and see the reopened square. The OrchardLedger fixture exercises a different possible cart route in CPU tests only.

### Rebuild the Windows trials

After packaging with the release scripts, run **Tools/Release/Test-Workforce.ps1** against that Windows build in a fresh test directory. From the repository root run the following with Python 3.11 or later. Supply the build directory containing **complete.json**, the test directory containing **User**, a new destination and the path to LLVM-MinGW.

```powershell
python tools/assemble_playtest.py $BuildDir $TestDir $NewGameDir
./tools/Test-WarReplay.ps1 -Compiler $Compiler -OutDir $NewReplayDir -TrialFolder $NewGameDir
```

Use the newly created destination for local play. Keep the runtime notices and the five trial subfolders with the game. The assembler checks the archive, smoke logs, save format and checksums. The separate replays check actual player actions and outcomes.

## The cart register

Open the grain register with **9, O** after building at Mill Hollow. Compare household, home and independent priorities from **Try Orders.cmd**. The grain register opens after the farm is built.

The production Story now drives both legs of Thomas Voss's trip. The ALDER6 envelope preserves the order and receipt ledger around ALDER5. A MILL 2 account reconciles donated food against native household meals. Earlier saves stay on their existing format until a new feature requires a newer record. Every save must decode and re-encode exactly before rotation.

Use **Tools/Test-Portable.ps1** for the CPU suite, **Tools/Release/Test-Workforce.ps1** for package replays, and **Tools/Release/Measure-Village.ps1 -Journey Orders** for the visible trip. The repository-level **tools/Test-WarReplay.ps1** checks both harvest years and the extracted trials.

## The first harvest

Open **9** at the home receiving yard to survey five connected parcels. The two saves in **Try Harvest.cmd** let you change the crew in May or resume the first cart in September. See the [player guide](PLAY-WINDOWS.md).

Run **Tools/Test-Portable.ps1** with LLVM-MinGW to test SeasonFarm, FarmTraffic and HarvestInterface alongside the earlier journeys. Use **Tools/Release/Test-Workforce.ps1** against the Windows package for cross-process journals, including the harvest pair. Run **Tools/Release/Measure-Village.ps1 -Journey Harvest** for the survey, timber frame, late summer and moving grain cart. Use **-Height 1440** for the standard preset at 2560 × 1440, or **-Ultra** for 4K Ultra.

The seasonal holding is separate from the original continuous Alder Brook production. Only the War Council advances full months. The village runs construction, hunger, movement and delivered inventory on native ticks. Gideon stops earning Mill timber while assigned. Mercy and Thomas have visible duties, with no separate milling and carriage wages. Each growing month credits the minimum eligible crew. Hungry months add no growth.

### Farm saves

A purchase wraps a canonical chapter, Council or Mill record in **ALDER5 HARVEST-1**. The single FARM 1 line preserves site, working crew, construction, dates, annual yields, time, a delivery and its receipts. The outer generation rotates. All inner generations are one. Reject unsupported nested versions before choosing a slot to write. Test a save with **Schemas/validate.py --native** and the current InspectSave executable. The Python report requires the native decoder for ALDER5.

### Rebuild on Windows

Keep the project and the isolated build scratch on a fast local drive with room for generated files. The Windows release script limits simultaneous compiler actions to two and requests local execution for this project. Keep the two engine versions on independent copies. Serialize engine builds on the same Windows account to avoid contention for the shared build log. The Python preflight and the editor build use the installed toolchain. Preview figures are never a substitute for a cooked game test.

## Mill Road

Press **Enter, 8, E** for a continuous march to Mill Hollow. Use **8, Enter** in the square, then **H** in the same book to return and **8, Enter** at home to unload. [Detailed controls](PLAY-WINDOWS.md)

Run **Tools/Test-Portable.ps1** to reproduce MillRoad, MillTrade, MillInterface and MillTimeline. These cover the officer and the far boundary, full ranks, turn geometry, stock conservation, the two exchange methods, active cargo and the campaign calendar. The engine extends the existing terrain with a continuous rising lane. It culls buildings and residents according to the view. Both economies run in one simulation independent of these meshes.

**Tools/Release/Test-Workforce.ps1** writes a pair of saves under a fresh GUID and restores them in a separate Windows process. **Measure-Village.ps1 -Journey Mill** follows the company up the road, enters first person, checks the square and verifies payment in the ledger. It advances native ticks between measured windows. The older Council and crossing checks remain separate.

### Save layout

RV-VILLAGE 11 permits positions up to the Mill Hollow boundary and delayed couriers up to 274 ticks. Once positions and orders fit at home, ordinary ordered formations can again use 10. ALDER4 MILL-ROAD-1 wraps exactly one account line followed by one RVSL chapter, potentially including ALDER3. The account records consumed and produced goods, issued and completed returns, native time and provisions taken from home. The manifest is the difference between issue and receipt counts. Neither changing camera nor loading can duplicate it. Before the first transaction, the old chapter or Council envelope remains sufficient. Keep the native inspector with the Python schema reader.

## The Sixth Wagon

After the six petitions, **7** opens the War Council in the same Unreal story. An active council lives in [ALDER3](Schemas/SCHEMA.md) with one copy of the local chapter. The regional cargo ledger spends local stocks, the road can hold a shipment, and live encounter results affect Massachusetts. Commander references follow the real independent forces. The book holds the local simulation during discrete regional turns. The strategic ledger does not stream terrain or render regional caravans.

Run WarJournal, WarCampaign and WarInterface with Tools/Test-Portable.ps1. The WarCouncil engine test compares two journal generations. Test-Workforce.ps1 repeats the decision in separate packaged processes. Use Measure-Village.ps1 with **-Journey War** for the opening book, the reservation and both outcomes. Add **-Journey Stand** or **-Journey Oath** in separate runs to measure live gameplay against the same build. [Windows controls](PLAY-WINDOWS.md)

For a longer check, run [Test-WarReplay.ps1](../../tools/Test-WarReplay.ps1) with -Compiler pointing to LLVM-MinGW clang++.exe and -OutDir pointing to a fresh folder. The test covers voluntary withdrawal, forced occupation, the return, a subsequent loss, paid cargo, actual households and both endings. Add -TrialFolder pointing to a fresh extracted game root to verify the two optional trial slots. The replay writes only to its new output directory. Trial inspection is read-only.

## Earlier household and company work

Follow the [Windows guide](PLAY-WINDOWS.md) to assign a household worker, offer permanent service and find the same person on the march. The [cast](ArtPipeline/Characters/README.md) now includes five rigged models. Enoch Pike and Reuben Fiske keep the same facial geometry, build and animation skeleton through work and enlistment. The rendering component checks the resident-to-member link anew when a different save reuses a company number. The Work Book and household illustration remain separate from the live figures.

The formation solver assigns files by persistent member number. Vacancies close within a file after a commission. New village records store formation mode in version 10. Earlier chapters continue through the previous solver. The [format notes](Schemas/SCHEMA.md) cover compatibility. Use the native inspector for full validation.

Run ServiceIdentity, CompanyMarch and FormationCodec through Tools/Test-Portable.ps1. The packaged cast probe loads two chapters in succession with different people in member slot 25. Use Measure-Village.ps1 with **-Journey Oath** for enlistment, close-up, marching and reloading. **-Journey Portrait** and **-Journey Sawyer** check both faces at work, including the separate working pose. **-Journey Stand** measures the small live crossing encounter. Use a fresh output directory for each run and repeat with **-Ultra** for the enhanced preset.

## Village controls

Use **4** from command view to plan one house or find the current crew. Press **Enter** to confirm. Arrows adjust by a metre. Mouse input previews terrain at grade. An unseen pointer position needs a preview before a second click can spend the supplies. **Esc** or right-click cancels. A house uses 30 timber, 15 funds, two idle people and 60 simulation seconds. The cart arrives at 30 seconds and the frame appears at 45. The completed dwelling returns the two builders and adds four new residents. See [the original construction kit](../../art/construction/README.md) and [its import procedure](ArtPipeline/Homestead/README.md).


**Who comes home?** The **K** family book now lets you call Jonas home or ask him to work through the crossing alarm. His actual workplace loses a hand when he is sheltered or hurt. You can appoint a relief worker and see who returns after the village is safe. The earlier fare still adds 0.05 food per simulation second at his farm after cash payment, or 0.04 timber at his yard after feed payment. Both require the first delivery and his actual employment.

The **J** Work Book transfers named workers and forecasts real output. The **F** camera follows the supply wagon and seated driver through curved turns. After the commission and letter, **G** on the chronicle follows the small independent command. Its people use their own stores and strategy. **O** frames the active crossing from overhead. Both overhead and officer views show the encounter phase, fit people, morale, officer presence, progress and separate inventories.

The scenario uses one village, six petitions, a seven-region strategic campaign, a 100-person company limit and a staged abstract defense. The household link covers one authored family. The full family campaign, large battles and intercolonial travel remain development targets. [Validation](../../docs/VALIDATION.md) and [performance](../../docs/PERFORMANCE.md) distinguish completed evidence, older results and the workloads behind each capture.

The [Windows play guide](PLAY-WINDOWS.md) covers the current Unreal controls and chapter. The [OpenGL preview](Preview/README.md) is a separate host with different controls and save files.

## Households

Use **L** or click the house to open a register. Select one of the four residents with **1–4**, choose a workplace with **Left / Right** and confirm with **Enter**. **F** leaves the book and follows this person. At the desk, **R** offers the volunteer a place in the company and **Enter** confirms. The old job loses a staffed seat. Use **J** to fill it. A named resident reserves a job immediately and starts producing on arrival. The Work Book distinguishes on-site workers, reserved places, household food and actual input shortages. Use **End** to move in close and **F10** for a clean view. See [the three trades](PLAY-WINDOWS.md#watch-enochs-first-shift). The animation pauses between strokes. Daily schedules remain future work.

## A Call Home

1. Build the first house and send Enoch Pike to the first farm. The shift has to start before he can ask to leave. If the village is under attack, finish the defense first.
2. Once he arrives, press **U** in command view to read the request. You can also find it in **L** or **J**. The book holds the clock. The family name, available substitute and supplies come from this village.
3. Choose an answer. Use **F** to follow Enoch or **G** for his paid substitute. **Esc** returns to the previous screen. If another register is open, close that too to let time pass.
4. Press **U** to review the outcome or **I** inside the request to see the family history. **J** opens the original work plot. A change of job, enlistment or evacuation can affect who comes back. The request happens once in this chapter.

| Reply | Cost | What changes |
|---|---|---|
| **1** Grant leave | 2 food | The plot loses a worker. He walks home and stays for 30 simulation seconds before setting out again. |
| **2** Arrange cover | 2 food and 8 funds | The named substitute reserves the place immediately and begins contributing after reaching the plot. |
| **3** Refuse | 3 village support | The original worker stays. The family remembers your refusal. |

Completing care earns 3 support, up to 100. The two adults at home still eat. Try **F5** on the way home and again during the return. **F9** loads the latest generation. **Shift + F9** restores the previous one. A closed job can leave a returning worker available for a new assignment.

## Resupply after a long build

With food waiting at the far-bank camp, close the books and press **M** in overhead view. The courier and the physical march take time. Watch **Carried** change when the company reaches camp. The same people continue to consume food while you build.

For an exhaustive check, run the following from the repository root. It checks every reachable ordering of up to three houses from both opening sequences and exercises near-capacity saves.

~~~powershell
./tools/Test-Frontage.ps1 -Compiler clang++.exe -OutDir ../frontage-check
~~~

## Play the workforce loop

Extract the complete game folder from the Windows Development ZIP and run `Revolutionary.exe`. Keep its neighboring directories together. Press **Enter** for a fresh chapter. **F9** continues a saved chapter.

Open **J** to pause and inspect the Work Book. Release one hand from plot 3, release the last hand from plot 1, then fill the opening at plot 3. Check that **Jonas Fiske** moves from the farm to the timber yard and that the forecasts change. Select Jonas and press **J** again to frame the worker. **Esc** closes the book without requesting a camera move. Save with **F5**, reload with **F9**, and check the same assignment. Recruiting a local should remove a civilian from the workforce and retain their name in the company. The [step-by-step guide](PLAY-WINDOWS.md#give-jonas-a-new-job) explains this check and the subsequent petitions and wagon journey.

Open **K**, then **J** to select Jonas's exact place. After the defense and repairs, **K**, **N**, then **1** reviews Daniel for a commission with six volunteers. The grant still costs real stores and requires 60 loyalty. The chronicle's **Y** requests a bridge watch. Daniel needs 60 loyalty after the cash fare or 85 after the feed agreement, plus fit people and provisions. **G** follows his command after the reply. **K**, then **I** retains his portrait and service history after departure or incapacity. Reopening the book or restoring a save cannot repeat the payment or request.

After the fourth petition, open **K** before the defense or during its first 12 seconds. **H** sends Jonas home. **U** leaves him on a late farm or timber shift, adding 0.12 food or 0.08 timber per simulation second during the encounter. Leave the choice unanswered to keep his regular shift. A late worker risks injury if progress is below 25 at the 25-second mark, or if the company retreats or loses. While he is away, **Y** in the family book fills his unchanged opening with an available civilian. Once the village is safe, an injured Jonas recovers over 45 simulation seconds, or **H** spends 4 village food on immediate care. Pause, open books and occupation hold recovery.

Use **C**, **B**, then **O** from overhead for the crossing. All stage times are simulation time from the start of the defense.

| Elapsed time | Encounter stage |
| --- | --- |
| 0 to 12 seconds | Gather at the crossing as the opposing column approaches |
| 12 to 28 seconds | Contest the crossing with nearby fit people and supplies |
| 28 to 38 seconds | Strain tests morale and local leadership |
| 38 to 45 seconds | Final stand or yielding opposition, with the result at 45 seconds |

Before 60 progress, shortages or scattered people can lose ground. Reaching 60 secures success for the remaining encounter. Officer presence is physical, so a camera change alone gives no advantage. Fit, supplied independent guards help only when they reach the crossing. The visible column withdraws after a successful defense. These remain abstract encounter rules rather than individual combat simulation.

| Control | Unreal action |
| --- | --- |
| F | Follow the wagon from command view or restore the previous camera |
| J | Open the Work Book, or show its selected workplace |
| K | Open or close the Sawyer family book |
| J / N / I in the family book | Jonas's shift / petition / Daniel's service record |
| H / U in the family book before danger | Bring Jonas home / ask him to work late |
| Y in the family book while Jonas is away | Assign an available relief hand |
| H in the family book when recovery is available | Spend 4 food on immediate care |
| Y / G on the completed chronicle | Request a reply / follow the independent command after its reply |
| O from overhead during defense | Frame the crossing |
| Arrows in the Work Book | Browse plots and named crew positions |
| Minus / equals in the Work Book | Release / assign one worker |
| WASD, left Shift, wheel | Move faster with Shift and zoom in command view |
| Arrows in command view / Home | Rotate or tilt the camera / reset it |
| Tab / Q | Lieutenant / sergeant view. Tab returns to command |
| Right-click, C / H | Ground order, crossing / depot order |
| N / I / P | Petitions / service records / company and council |
| 1–4 in command view | Farm / timber yard / workshop / house |
| R / T | Local / outside recruitment |
| X / V / B | Route or blocking petition / supply priority / defense or return |
| Space / Z | Pause / quarter-speed time |
| F5 / F9 / Shift + F9 | Save / latest / previous generation |
| F10 | Clean view with camera controls available and desk actions disabled |

Book-specific bindings take precedence. Close a book before field commands. Restore the HUD with F10 before saving, issuing orders or changing time controls. First-person play provides officer movement, presence and command. The phase display reports the same morale and progress in both views.

## Construction art

Import the original village kit and then use the separate checks for the [two construction stages](ArtPipeline/Homestead/README.md) and [handcart bed, wheels and timber](ArtPipeline/Handcart/README.md). The full kit package requires all five meshes. The bed and load have a common origin. Two instances of the axle-centred wheel turn with distance. The portable domain owns cargo, contact positions and phase changes.

## Portable tests and save inspection

Run PowerShell 7 from this project directory. Use 64-bit LLVM-MinGW and **Python 3.11 or later**, including for the release scripts. The portable compiler configuration uses C++17 with warnings as errors.

```powershell
$Compiler = (Get-Command clang++.exe).Source
./Tools/Test-Portable.ps1 -Compiler $Compiler
python -B ./Schemas/validate.py ./Schemas/interrupted.sav ./Schemas/succession.sav
./Tests/build/InspectSave.exe $SaveFile
```

`Test-Portable.ps1` rebuilds and runs **44 suites**. CareTests checks the family, return at the end of a production second, and evacuation. CallPage checks the choices by key and by mouse. CallJourney verifies both saved walks and the rendered cast inputs throughout care. Other suites check camera clipping, arrival accounting, the Work Book, task animation, three transfers with saves and a workshop input bonus. Earlier suites cover resident identity, saved commutes, volunteering, v6 household migration, house placement, a resupply order, crew identity, pose replay, shift relief, household input, crossing rules and crossing cast movement. Existing suites cover household economics, family-book actions, allied patrols, wagon turns, woodland, workforce, journals, inventories and recovery. It also builds `InspectSave.exe` and checks the two committed legacy fixtures. The separate clock and family candidate suites do not establish a completed family campaign in the playable host. Use the current [validation record](../../docs/VALIDATION.md) for results.

The **eight Unreal automation tests** cover Residents, Homestead, VillageRoundTrip, IndependentGeneral, ReturnFare, Workforce, SawyerHousehold and BrookWatch. See [validation](../../docs/VALIDATION.md). Automation does not replace packaged play, image inspection or frame measurements.

Set `$SaveFile` to the save you want to inspect. **InspectSave is read-only** and uses the live native codecs for village 1/3/4/5/6/7/8/9/10 and ALDER1/ALDER2, including nested workforce and recovery constraints. Exit 0 means valid, 1 means rejected or unreadable, 2 means unsupported and protected, and 3 means no filename was supplied. It accepts multiple files and reports counts without printing character names or history text.

The Python inspector checks the original local layouts and delegates newer village layouts to the native inspector. For version 10, supply an up-to-date InspectSave binary. For ALDER2 it checks the outer framing, reports `NATIVE VALIDATION REQUIRED`, and exits 2 without a save-validity verdict. Use InspectSave for the full recovery check. See [the schema](Schemas/SCHEMA.md) for exact layouts and compatibility rules.

## Build the Unreal candidate

Use Unreal **5.9** for the production project, imports, packaging and visual checks. Use [the isolated-engine procedure](Tools/DUAL-UE.md) only for the separate **5.8 compilation check**. That clone is not the art import or packaged-play project. Runtime verification covers 5.9.

Set `$EngineRoot` to the installed folder containing `Engine`, `$CacheRoot` to writable cache storage, and `$Lease` to the absolute shared `gpu-production.lock` path in an existing directory. The Windows toolchain uses Visual Studio 2022 Build Tools, MSVC, a Windows SDK and the .NET Framework SDK.

For an optional second writable data cache during 5.9 packaging, set the process environment variable `UE-LocalDataCachePath` to an existing local directory before running the release tool. The 0.10 package used this after Zen exited during an earlier validation. The tool keeps the installed engine cache and Zen in the graph and adds the file store for validation, tests and cooking. An unset, empty or `None` path leaves the default graph in place. For example, in a fresh PowerShell process use `[Environment]::SetEnvironmentVariable("UE-LocalDataCachePath", $CacheRoot, "Process")`. This setting expires when the process exits.

```powershell
$UE = @{
    EngineRoot=$EngineRoot
    LockPath=$Lease
    CacheRoot=$CacheRoot
}
./Tools/Unreal.ps1 @UE -Action Plan
./Tools/Unreal.ps1 @UE -Action Smoke
./Tools/Unreal.ps1 @UE -Action Play
```

Plan inspects the engine. Smoke builds the editor target and runs the scripted village with NullRHI, requiring a successful exit and its pass marker. Play builds and opens the editor game. These checks are separate from cooked-package validation.

Complete the art imports in the production project before packaging. Start from the original [Blender village sources](../../art/README.md) and [character sources](../../art/characters/README.md), then follow these required steps.

1. Validate and import the [village kit and ground](ArtPipeline/README.md) with `Stage.ps1` and `Stage-Ground.ps1`. Keep the kit's successful import receipt.
2. Import the [skeletal cast](ArtPipeline/Characters/README.md) with `Stage-Cast.ps1 -Action Import`, then run its smoke check.
3. Stage both [woodland jobs](ArtPipeline/Woodland/README.md) with `Stage-Woodland.ps1 -Job Surfaces` and `-Job Foliage`. Keep the eight meshes and three landscape materials in the same project. Run `./ArtPipeline/Stage-Furrow.ps1 -EngineRoot $env:UE_ROOT -LockPath $env:REV_GPU_LOCK` once to add the separate close-up soil material.
4. Generate, validate and import the [seated teamster](ArtPipeline/Teamster/README.md). Set `$TeamsterMeshes` to its generated folder and `$ProjectDir` to this production project.

```powershell
./ArtPipeline/Teamster/Stage-Teamster.ps1 -EngineRoot $EngineRoot -LockPath $Lease -ProjectDir $ProjectDir -MeshRoot $TeamsterMeshes
```

Retain each successful receipt and verify the imported assets before packaging. Both `SM_RV_Teamster` and `M_RV_Teamster` must be present under `/Game/Revolutionary/Characters/Teamster`. The teamster is decorative seated art attached to the wagon, without a separate citizen simulation or skeletal animation. Generated Unreal assets, caches and binaries stay out of source control. Primitive fallbacks can keep an incomplete checkout runnable, so a successful launch alone does not establish that the art is present.

Keep the eight original campaign images with the project. `Campaign/company_portraits_sheet.jpg` and `company_13_24.jpg` supply the 24 fixed portrait bindings. `alder_brook.jpg` and `refuge.jpg` supply the village and camp illustrations. The family request uses `care.jpg`. The household register uses `doorstep.jpg` and the Work Book uses `yard.jpg` for timber yards and `workday.jpg` elsewhere while there is room below the site list. The module stages these files as runtime dependencies and the widget reads them from `Campaign`. They do not need a separate texture import.

For the release workflow, supply **absolute paths**. `$Run` is a fresh output directory outside the project and engine. `$Kit` contains the Blender manifest, and `$Receipt` is its successful KitImport JSON. Use a distinct run directory for each attempt.

```powershell
$Project = (Resolve-Path ./Revolutionary.uproject).Path
./Tools/Release/Invoke-Release.ps1 -Action Package -Project $Project -EngineRoot $EngineRoot -RunDir $Run -LeaseFile $Lease -KitDir $Kit -Receipt $Receipt
./Tools/Release/Verify-Release.ps1 -RunDir $Run -ExpectedSha256 $RetainedDigest
$GameDir = Join-Path $Run 'archive/Windows'
```

Retain the completion digest printed by a successful package as `$RetainedDigest`. Packaging snapshots the source, builds and runs automation, cooks, checks the matching engine prerequisites, and verifies source and archive inventories. Source configuration changes remain failures. Only the two known generated editor/cooker file-order logs are excluded from source inventory. Verification establishes package bytes and build evidence. Interactive play and rendering are separate checks.

## Packaged play tests and measurements

Run these **after a successful package and archive verification**. Every output directory must be new and outside the packaged Windows directory. Keep the shared lease across all coordinated graphics work and retain the original archive unchanged.

```powershell
./Tools/Release/Test-Workforce.ps1 -GameDir $GameDir -OutputDir "$Run/workforce-check" -LockPath $Lease
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/work-2160" -LockPath $Lease -Height 2160 -WorkFrames
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/work-1440" -LockPath $Lease -Height 1440 -WorkFrames
```

`Test-Workforce.ps1` runs village and cast smoke checks plus separate save and restore processes using NullRHI. The household run verifies both the saved walk and the later enlistment in separate processes. It requires their pass markers and uses an isolated test user directory and unique save identifier. This verifies packaged logic and persistence, not graphics.

`-WorkFrames` captures **work-book, timber-yard, delivery and officer** views. Omitting it selects **overview, village-close, panorama and crossing** instead.

```powershell
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/village-2160" -LockPath $Lease -Height 2160
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/village-1440" -LockPath $Lease -Height 1440
```

Journey captures write four views with gameplay markers. Run `-Journey Yard` for the rejected and accepted locations, delivery and foundation. Use `-Journey Raising` for a continuous build and `-Journey Sawyer` for the work register, the first employee, paid relief and the returning worker. Each needs its own unused output folder. Test-Workforce writes and reloads a mid-delivery and a frame-stage generation in separate processes. Read [the import procedure](ArtPipeline/TimberYard/README.md) before staging a clean project. Add `-Journey Call` to measure the request, walk, paid cover and decision. Choose `-Journey Portrait` for two angles on the worker, a close view of the substitute and a page of family history. Both use live play between views, with simulation steps to cross longer journeys and the care interval. The two new isolated launches in Test-Workforce check saves while leaving and returning. Residents uses a fresh completed house, tests a ray from the camera through the house, opens the register, follows the selected adult on a live walk and checks their name on the roll after volunteering. The register holds the simulation clock while open. The synthetic hit checks the same house selection code used by a left-click. Site checks a rejected and an accepted site, a cart and a restored foundation at controlled checkpoints. House follows the entire minute in a single live chapter. Use -TraceFrames in a separate diagnostic run to capture an Unreal Insights trace. Instrumentation can change the timings. The 0.10 modes cover Jonas's shelter and return, his injury and care offer, and a live crossing encounter. Run each separately from `-WorkFrames`.

```powershell
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/fare-1440" -LockPath $Lease -Height 1440 -Journey Fare
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/feed-1440" -LockPath $Lease -Height 1440 -Journey Feed
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/haul-1440" -LockPath $Lease -Height 1440 -Journey Haul
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/watch-1440" -LockPath $Lease -Height 1440 -Journey Watch
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/shelter-1440" -LockPath $Lease -Height 1440 -Journey Shelter
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/care-1440" -LockPath $Lease -Height 1440 -Journey Care
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/stand-1440" -LockPath $Lease -Height 1440 -Journey Stand
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/site-2160" -LockPath $Lease -Height 2160 -Journey Site
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/house-2160" -LockPath $Lease -Height 2160 -Journey House
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/trades-1440" -LockPath $Lease -Height 1440 -Journey Trades
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/trades-2160" -LockPath $Lease -Height 2160 -Journey Trades -Ultra
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/neighbors-2160" -LockPath $Lease -Height 2160 -Journey Residents -Ultra
```

`Stand` continues one live defense through approach, lieutenant view, overhead hold and the opposing withdrawal. It samples at least 12 seconds per view and waits for victory before the final capture. `Shelter` and `Care` advance ordinary gameplay through scripted checkpoints, then inspect paused household or work screens. The last `Care` image shows the care offer after recapture. The automation separately exercises paying for care. The older `Haul` and `Watch` modes hold simulation at posed visual checkpoints. Their frame timings describe those views and do not establish live wagon or battle performance.

Repeat with `-Height 2160` and fresh output folders for 4K. Visual sign-off requires **Measure-Village.ps1** on the cooked package at both resolutions, inspection of the resulting journey images, and matching gameplay and import markers. Keep the source revision, receipts and timings together. The new results will be added to [docs/PERFORMANCE.md](../../docs/PERFORMANCE.md) after verification.

The measurement tool uses the cooked Development executable, D3D12, the selected launcher settings, native 3840×2160 or 2560×1440 output, 100% render scale and disabled dynamic resolution. It checks four full-size PNGs and frame sample records. Outputs include `timing.csv` with mean and percentile frame intervals, peak process working set, and device samples when `nvidia-smi` is available. Captures are under the output's isolated `TestUser/Saved/VillageFrames` directory. The scenarios start fresh and do not load player saves. Inspect the images and pass markers. Frame intervals include game work and scheduling delays.

Keep the archive unchanged. For a manual play copy, put `Tools/Release/Play 4K Ultra.cmd`, `Tools/Release/Play 4K.cmd`, `Tools/Release/Play 1440p.cmd` and `PLAY-WINDOWS.md` beside the bootstrap. The Ultra launcher requests 4K with additional near-contact shadows and five directional cascades.

To verify compatibility, point `$PriorRun` at an earlier `Test-Workforce.ps1` results directory, such as 0.11. The standalone test copies only the two GUID-named test slots, replays the original scenario against both generations and checks that both originals and copies retain their hashes.

```powershell
./Tools/Release/Test-SavedShift.ps1 -GameDir $GameDir -PriorTestDir $PriorRun -OutputDir "$Run/old-workforce" -LockPath $Lease
```

## Save continuity and the preview

Unchanged workforce defaults keep the original village-3 bytes. Managed targets or a changed civilian priority register use village 4 inside the existing ALDER1/ALDER2 story envelopes. A recorded crossing victory or household shift uses village 5 to retain the victory time, absence, relief worker and remaining recovery time. Village 6 adds the active site or completed custom plots, including the named crew and canonical cart pose. Village 7 adds named residents and their paths in the same slots. A family request adds a Village 8 record. Earlier saves retain the prior minimal version until a request opens. See [the schema](Schemas/SCHEMA.md) for the native validation step. Existing supported saves remain readable. Earlier builds cannot be assumed to read the new records.

Civilian IDs form their own persistent register. Companion casualties do not erase civilians with the same numeric ID. Original local-recruit names remain readable alongside retained civilian names. The household agreement derives from the saved fare choice. Loading it neither charges the fare again nor resends an answered letter.

Unreal writes `Revolutionary_Workforce_v1_A/B`. It reads the old `Revolutionary_ReturnFare_v1_A/B` only when both new slots are absent, and never writes those older slots. A previous-generation restore changes memory. The next save rotates the journal normally. Unsupported future records and unreadable slots block writes. Keep both slots when backing up a campaign.

The separate OpenGL preview shares the portable domain and preserves workforce data, with its own interface and worker presentation. **J still gives council relief there.** Its new single slot is `%LOCALAPPDATA%\Revolutionary\ReturnFare-v3.sav`, with read-only fallback to older preview files only when newer files are absent. The shipped 0.6 preview retains its original behavior. Unreal, preview and Godot saves are separate.

```powershell
./Preview/Build.ps1 -Compiler $Compiler -Output ./Preview/Generated/Village.exe
```

Omitting the optional kit and audio inputs builds a silent preview with procedural substitutes. [Preview/README.md](Preview/README.md) provides the art/audio options, CPU recovery and save-compatibility tests, and leased OpenGL smoke commands. Preview checks do not establish Unreal package performance.

## Scope and original assets

This remains one village chapter with player-sited homes and timber yards, fixed farms and workshops, six petitions and a recovery branch. The personal company has 100 living places. Commissioned companions take six volunteers and become independent commands. The visible local patrol demonstrates a small command using its existing identities and strategy. It does not establish large autonomous armies or full battles. The larger thirteen-colony world, battles of up to 5,000 total combatants and full family campaign remain development goals. The current defense can wound companions. Tests inject permanent casualties to verify persistence and succession.

The original fiction, founding profiles and illustrations are in `Campaign`. Validate with `python -B Campaign/validate.py` and regenerate shared content with `python -B Campaign/generate_story.py`. [The Blender village sources](../../art/README.md), [character sources](../../art/characters/README.md), [Unreal import tools](ArtPipeline/README.md), [teamster pipeline](ArtPipeline/Teamster/README.md) and `Audio` generators provide the original asset inputs. Preview illustrations and embedded audio have separate integration paths. Preserve the authoritative simulation in metres at 20 Hz. The Unreal host converts scene positions to centimetres.
