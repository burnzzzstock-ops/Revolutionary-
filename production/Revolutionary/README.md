# Revolutionary 0.8 development | The Return Fare

**The village and crossing.** The Work Book lets you transfer civilian labor, inspect forecasts and follow the selected person with **Show site**. The **F** camera follows the supply wagon. The defense now shares a timer, progress, orders, carried stores and camp reserves between overhead and officer views. The village includes original woodland, a flowing brook and revised bridge geometry.

The scenario still uses one map, six petitions, a 100-person company limit and a timed defense. The full family campaign, large battles and intercolonial travel are development targets. [Validation](../../docs/VALIDATION.md) and [performance](../../docs/PERFORMANCE.md) describe the exact evidence.

The [Windows play guide](PLAY-WINDOWS.md) covers the current Unreal controls and chapter. The [OpenGL preview](Preview/README.md) is a separate host with different controls and save files.

## Play the workforce loop

Extract the complete game folder from the Windows Development ZIP and run `Revolutionary.exe`. Keep its neighboring directories together. Press **Enter** for a fresh chapter. **F9** continues a saved chapter.

Open **J** to pause and inspect the Work Book. Release one hand from plot 3, release the last hand from plot 1, then fill the opening at plot 3. Check that **Jonas Fiske** moves from the farm to the timber yard and that the forecasts change. Select Jonas and press **J** again to frame the worker. **Esc** closes the book without requesting a camera move. Save with **F5**, reload with **F9**, and check the same assignment. Recruiting a local should remove a civilian from the workforce and retain their name in the company. The [step-by-step guide](PLAY-WINDOWS.md#give-jonas-a-new-job) explains this check and the subsequent petitions and wagon journey.

| Control | Unreal action |
| --- | --- |
| F | Follow the wagon from command view or restore the previous camera |
| J | Open the Work Book, or show its selected workplace |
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
| F10 | Clean view; camera remains available, desk actions are hidden |

Book-specific bindings take precedence. Close a book before field commands. Restore the HUD with F10 before saving, issuing orders or changing time controls. First-person play currently provides officer movement, presence and command; defense uses a timed holding-and-supply calculation.

## Portable tests and save inspection

Run PowerShell 7 from this project directory. Use 64-bit LLVM-MinGW and Python. The portable compiler configuration uses C++17 with warnings as errors.

```powershell
$Compiler = (Get-Command clang++.exe).Source
./Tools/Test-Portable.ps1 -Compiler $Compiler
python -B ./Schemas/validate.py ./Schemas/interrupted.sav ./Schemas/succession.sav
./Tests/build/InspectSave.exe $SaveFile
```

`Test-Portable.ps1` rebuilds and runs 20 programs covering woodland placement, the defense display, workforce allocation and stress, staffing serialization, the draft team, work paths, Work Book input, village and campaign rules, journals, generals, inventories, recovery, clock and family candidates. It also builds `InspectSave.exe` and checks the two committed legacy fixtures. The clock and family candidate tests do not establish a completed family campaign in the playable host.

Set `$SaveFile` to the save you want to inspect. **InspectSave is read-only** and uses the live native codecs for village 1/3/4 and ALDER1/ALDER2, including nested workforce and recovery constraints. Exit 0 means valid, 1 means rejected or unreadable, 2 means unsupported and protected, and 3 means no filename was supplied. It accepts multiple files and reports counts without printing character names or history text.

The Python inspector independently checks village 1/3/4 and ALDER1. For ALDER2 it checks the outer framing, reports `NATIVE VALIDATION REQUIRED`, and exits 2 without a save-validity verdict. Use InspectSave for the full recovery check. See [the schema](Schemas/SCHEMA.md) for exact layouts and compatibility rules.

## Build the Unreal candidate

Use Unreal **5.9** for production. [The isolated-engine procedure](Tools/DUAL-UE.md) describes separate 5.9 and 5.8 compile copies. The 0.8 editor target also compiled in a separate 5.8 project. Packaging and rendered tests used 5.9 only.

Set `$EngineRoot` to the installed folder containing `Engine`, `$CacheRoot` to writable cache storage, and `$Lease` to the absolute shared `gpu-production.lock` path in an existing directory. The Windows toolchain uses Visual Studio 2022 Build Tools, MSVC, a Windows SDK and the .NET Framework SDK.

```powershell
$UE = @{ EngineRoot=$EngineRoot; LockPath=$Lease; CacheRoot=$CacheRoot }
./Tools/Unreal.ps1 @UE -Action Plan
./Tools/Unreal.ps1 @UE -Action Smoke
./Tools/Unreal.ps1 @UE -Action Play
```

Plan inspects the engine. Smoke builds the editor target and runs the scripted village with NullRHI, requiring a successful exit and its pass marker. Play builds and opens the editor game. These checks are separate from cooked-package validation.

Import the [Blender kit](ArtPipeline/README.md), [character assets](ArtPipeline/Characters/README.md) and generated ground content before packaging. Build the [woodland and surface set](ArtPipeline/Woodland/README.md) in the same project. The normal village measurement checks for all seven species, all three landscape materials and a marked person at the timber yard in workforce mode. Retain the successful kit import receipt. Generated assets, caches and binaries stay out of source control. The controller uses engine primitives as fallbacks; missing imports can therefore produce a runnable but visually incomplete scene.

For the release workflow, supply **absolute paths**: `$Run` is a fresh output directory outside the project and engine; `$Kit` contains the Blender manifest; `$Receipt` is its successful KitImport JSON. Use a distinct run directory for each attempt.

```powershell
$Project = (Resolve-Path ./Revolutionary.uproject).Path
./Tools/Release/Invoke-Release.ps1 -Action Package -Project $Project -EngineRoot $EngineRoot -RunDir $Run -LeaseFile $Lease -KitDir $Kit -Receipt $Receipt
./Tools/Release/Verify-Release.ps1 -RunDir $Run -ExpectedSha256 $RetainedDigest
$GameDir = Join-Path $Run 'archive/Windows'
```

Retain the completion digest printed by a successful package as `$RetainedDigest`. Packaging snapshots the source, builds and runs automation, cooks, checks the matching engine prerequisites, and verifies source and archive inventories. Source configuration changes remain failures. Only the two known generated editor/cooker file-order logs are excluded from source inventory. Verification establishes package bytes and build evidence; interactive play and rendering are separate checks.

## Packaged play tests and measurements

Run these **after a successful package and archive verification**. Every output directory must be new and outside the packaged Windows directory. Keep the shared lease across all coordinated graphics work and retain the original archive unchanged.

```powershell
./Tools/Release/Test-Workforce.ps1 -GameDir $GameDir -OutputDir "$Run/workforce-check" -LockPath $Lease
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/work-2160" -LockPath $Lease -Height 2160 -WorkFrames
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/work-1440" -LockPath $Lease -Height 1440 -WorkFrames
```

`Test-Workforce.ps1` runs village and cast smoke checks plus separate save and restore processes using NullRHI. It requires their pass markers and uses an isolated test user directory and unique save identifier. This verifies packaged logic and persistence, not graphics.

`-WorkFrames` captures **work-book, timber-yard, delivery and officer** views. Omitting it selects **overview, village-close, panorama and crossing** instead:

```powershell
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/village-2160" -LockPath $Lease -Height 2160
./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/village-1440" -LockPath $Lease -Height 1440
```

The measurement tool uses the cooked Development executable, D3D12, the quality settings in `Play 4K.cmd`, native 3840×2160 or 2560×1440 output, 100% render scale and disabled dynamic resolution. It checks four full-size PNGs and frame sample records. Outputs include `timing.csv` with mean and percentile frame intervals, peak process working set, and device samples when `nvidia-smi` is available. Captures are under the output's isolated `TestUser/Saved/VillageFrames` directory. The scenarios start fresh and do not load player saves. Inspect the images and pass markers. Frame intervals include game work and scheduling delays.

Keep the archive unchanged. For a manual play copy, put `Tools/Release/Play 4K.cmd`, `Tools/Release/Play 1440p.cmd` and `PLAY-WINDOWS.md` beside the bootstrap. The two launchers request fixed native output with the same quality controls.

To verify compatibility, point `$PriorRun` at the 0.7 `Test-Workforce.ps1` results directory. The standalone test copies only the two GUID-named test slots, replays the original scenario against both generations and checks that both originals and copies retain their hashes.

```powershell
./Tools/Release/Test-SavedShift.ps1 -GameDir $GameDir -PriorTestDir $PriorRun -OutputDir "$Run/old-workforce" -LockPath $Lease
```

## Save continuity and the preview

Unchanged workforce defaults keep the original village-3 bytes. Managed targets or a changed civilian priority register use village 4 inside the existing ALDER1/ALDER2 story envelopes. Civilian IDs form their own persistent register; companion casualties do not erase civilians with the same numeric ID. Original local-recruit names remain readable alongside retained civilian names.

Unreal writes `Revolutionary_Workforce_v1_A/B`. It reads the old `Revolutionary_ReturnFare_v1_A/B` only when both new slots are absent, and never writes those older slots. A previous-generation restore changes memory; the next save rotates the journal normally. Unsupported future records and unreadable slots block writes. Keep both slots when backing up a campaign.

The separate OpenGL preview can be rebuilt with the 0.7 domain and preserves workforce data, but its interface and worker presentation are not the Unreal Work Book. **J still gives council relief there.** Its new single slot is `%LOCALAPPDATA%\Revolutionary\ReturnFare-v3.sav`, with read-only fallback to older preview files only when newer files are absent. The shipped 0.6 preview retains its original behavior. Unreal, preview and Godot saves are separate.

```powershell
./Preview/Build.ps1 -Compiler $Compiler -Output ./Preview/Generated/Village.exe
```

Omitting the optional kit and audio inputs builds a silent preview with procedural substitutes. [Preview/README.md](Preview/README.md) provides the art/audio options, CPU recovery and save-compatibility tests, and leased OpenGL smoke commands. Preview checks do not establish Unreal package performance.

## Scope and original assets

This remains one village chapter with fixed construction plots, six petitions and a recovery branch. The personal company has 100 living places. Commissioned companions take six volunteers and become independent commands. The larger thirteen-colony world, battles of up to 5,000 total combatants and full family campaign remain development goals. The current defense can wound companions. Tests inject permanent casualties to verify persistence and succession.

The original fiction and founding profiles are in `Campaign`; validate with `python -B Campaign/validate.py` and regenerate shared content with `python -B Campaign/generate_story.py`. [The Blender source bundle](../../art/README.md), [Unreal import tools](ArtPipeline/README.md), [character pipeline](ArtPipeline/Characters/README.md) and `Audio` generators provide the original asset inputs. Preview illustrations and embedded audio have separate integration paths. Preserve the authoritative simulation in metres at 20 Hz. The Unreal host converts scene positions to centimetres.
