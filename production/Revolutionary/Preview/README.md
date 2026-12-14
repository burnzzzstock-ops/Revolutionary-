# Revolutionary · The Return Fare

Extract the ZIP and run **ReturnFare.exe**. This separate Windows OpenGL preview runs the portable C++ game logic shared with the Unreal project. It has its own controls and saves. The 0.6 preview adds *After the Crossing* to the native story. Rebuilding this source with the 0.7 domain preserves named civilian identities in a separate save file. The playable Jobs / Work Book interface belongs to the Unreal build. Here **J** still invokes council relief.

## A first playthrough

1. Press **Enter**. Add a farm with **1**. Visit **N** and choose a response with **1** or **2**. Your choices change supplies, public support and individual loyalties.
2. Recruit with **R** or **T**, settle the wage petition and decide the return fare. **I** shows each companion’s portrait, background and appointment options. Keep both field offices filled.
3. Close the journal. Watch the wagon reach camp. Press **N** to decide how the families get home. If you let them use the road, close the journal for 12 simulation seconds.
4. **C** calls your company to the bridge. **B** begins the 45-second defense. Earn 60 points through presence, supplies and help. The wagon waits during this fight. After the fourth petition and any wagon delay, open **N** before or during the defense to withdraw or evacuate. Losing the timed defense triggers occupation. F1 shows what is in camp and what travels with the company.
5. After victory, **N** opens the repairs. At supper use **Q** and **E** to review a nominee and the six departing companions. Choose whether to commission them. **Y** asks the new general for help. They can refuse. **F5** saves in the field and **F9** loads.

## After the Crossing

- In the crossing journal, **B** stands at the bridge. **1** withdraws and keeps the village friendly. **2** evacuates the company to the ridge and seals the village. Both departures strand the wagon.
- **N** opens the current recovery entry. **1** and **2** show the two proposals. Hovering is unnecessary to see costs, reactions and reasons. An unavailable speaker leaves a situation report. Friendly withdrawal skips the two winter camp entries.
- When neither withdrawal payment is possible, **3** records the unmet obligation. At an unaffordable winter camp entry, **3** starts a 90-second shift. Up to three named members work and cannot be controlled. Close the journal to advance time. Use Space if the field is paused.
- During occupation the top bar shows refuge goods. The journal lists each store separately. Construction, recruitment and council buying are unavailable. **N** then **B** starts the return. The company sets out for the crossing. Press **C** to rally there again. Keep a living company member within seven metres for twelve uninterrupted seconds. **F** falls back and clears the hold.
- After recapture, resolve the two homecoming decisions in **N**. The last repair takes effect immediately or after 16 seconds, according to your choice. The original commission decision resumes. **O** opens the recovery record.

Enter the field with **Tab**. **Q** swaps the lieutenant and sergeant when both offices are filled. **F1** pauses play and opens the ledger. Close the ledger with **F1** or **Esc** before issuing another action.

| Control | Action |
| --- | --- |
| WASD, Shift | Pan the command camera or walk as the officer. Hold Shift for speed. |
| Wheel, Home | Zoom in command view, reset camera. |
| Right-click, C | Send the band to dry ground or rally at the bridge. |
| Tab, Q, Esc | Enter or leave officer view, switch officer, return to command. |
| Mouse | Look around in first person. Alt+Tab releases focus and suspends simulation. |
| 1, 2, 3, 4 | Farm, timber yard, workshop, house. |
| R, T | Recruit a local worker or hire an outsider. |
| K | Order the company to camp to collect supplies. The wagon fills camp stores. |
| N, I | Open or close petitions and service records. Both pause the world. |
| Q, E | Browse appointments or choose a nominee at supper. |
| 1, 2 in a panel | Make a decision or appoint a field officer. |
| Y | Send a request after the commission. |
| X, V | Stop or resume the wagon, cycle balanced, army and reserve policies. |
| B | Start a defense. |
| H, L, J | Protect the harvest, raise a levy, give relief. |
| P | Appoint the first eligible companion as sergeant between defenses. |
| G, U | Commission the sergeant with six companions, toggle recruitment funding for the latest general. |
| F1 | Inspect officers, council cooldown, supplies and the latest allied command. |
| Space, Z | Tactical pause, quarter speed. |
| M | Toggle village, cart and movement sounds in a build with embedded audio. |
| F5, F9 | Save or load one slot at `%LOCALAPPDATA%\Revolutionary\ReturnFare-v3.sav` when built from the 0.7 source. |

If the 0.7 slot `ReturnFare-v3.sav` is absent, F9 reads the 0.6 `ReturnFare-v2.sav`. It tries the original `ReturnFare-v1.sav` only when both newer paths are absent. Older files are read-only migration sources. All new saves go to v3 and leave both earlier files untouched. An existing unreadable, corrupt or unsupported newer file blocks fallback to older progress. A newer-format record also blocks overwriting the v3 slot. The shipped 0.6 executable keeps its original v2 behavior.

The recovery journal also accepts F5 and F9. Saving checks a candidate round trip and writes a temporary file before replacing the single slot. Loading checks the full record before applying it and recenters the camera. The world's clock, officer identity, orders, cargo and named civilian workforce are authoritative. Camera pan, zoom, head orientation, open ledger and audio playback position are local presentation settings. Unreal and Godot use separate save locations and host-specific interfaces.

## Build and check

Use a 64-bit LLVM-MinGW distribution with clang++ and windres. The optional art import uses Python and the adjacent ArtPipeline scripts. Run these commands from the Revolutionary directory after setting the three input paths. The Audio argument points to the original bank's Waves directory, with its bank.json sibling in the parent folder.

```powershell
.\Preview\Build.ps1 -Compiler $Clang -Kit $Manifest -Audio $Waves -Output .\Preview\Generated\Village.exe
$check = Start-Process -FilePath .\Preview\Generated\Village.exe -ArgumentList '--smoke' -WorkingDirectory .\Preview\Generated -WindowStyle Hidden -PassThru -Wait
if ($check.ExitCode -ne 0) { throw "Preview smoke exit $($check.ExitCode)" }
```

The refuge painting is embedded as resource 504. Build.ps1 looks first in Campaign, then in prototype/data at the repository root. Pass -Refuge with an explicit JPEG path when building a standalone copy. The optional -Module path selects a compatible Source/Revolutionary module for staging checks. The kit and audio arguments are independent options. Omitting the kit builds with procedural substitutes throughout. Omitting audio gives a silent build. Only the executable is needed to run. Keep generated resources, local paths and binaries outside source control. Respect the shared GPU lease during renderer checks.

Use --cpu-recovery to run the input and persistence checks with no graphics context. Use --smoke-recovery under the shared GPU lease to include the ten baseline captures plus six recovery captures. Exit codes 40-77 cover the recovery checks. The shortage check uses a deliberately empty carried-food fixture.

`SaveCompatibilityTests.cpp` exercises the actual preview save methods without creating a window, graphics context or audio device. It redirects the process save directory into a temporary fixture folder, verifies v3/v2/v1 precedence, keeps legacy files byte-identical, preserves named staffing through save/load and rejects fallback or overwrite for locked and newer-format current records. It also checks corrupt-current and corrupt-legacy behavior. With `$Clang` pointing to LLVM-MinGW, run this CPU check from the Revolutionary directory.

```powershell
$Module = (Resolve-Path .\Source\Revolutionary).Path
$Checks = (New-Item -ItemType Directory -Force (Join-Path $env:TEMP 'Revolutionary-save-checks')).FullName
$SaveCheckExe = Join-Path $Checks 'SaveCompatibilityTests.exe'
& $Clang -std=c++17 -O2 -Wall -Wextra -Werror -DPREVIEW_BLOCKOUT=1 -I $Module .\Preview\SaveCompatibilityTests.cpp "$Module\Domain\Village.cpp" -static -lopengl32 -lgdi32 -luser32 -lole32 -lwindowscodecs -luuid -o $SaveCheckExe
if ($LASTEXITCODE -ne 0) { throw 'Save compatibility check did not compile.' }
Push-Location $Checks
try {
    & $SaveCheckExe
    if ($LASTEXITCODE -ne 0) { throw 'Save compatibility check failed.' }
} finally { Pop-Location }
```

The hidden smoke needs desktop OpenGL. It reads the actual 1600 × 900 back buffer for the title, command scene, petition, company, stationary and walking officers, defense, commission, reply and ledger. Each run writes ten BMPs to the working directory. Use a dedicated checks folder. The smoke uses an isolated temporary save there. It exercises click projection, delayed orders, both recruitment types, construction, pause, officer changes, save and reload, defense, commission, replacement appointment, funding, policy and the ledger. It checks embedded samples with a silent in-memory mix when audio is enabled. Actual device output requires a live listening test.

| Exit | Area |
| --- | --- |
| 0 | Checks passed |
| 2–7 | Window, graphics context, font or rendering problem |
| 11–13 | Scratch path, command capture or bridge pick |
| 14–19 | Economy, pause, officer identity or officer capture |
| 20–21 | Save write or exact restoration |
| 22–25 | Defense, commission, council or ledger |
| 26 | Embedded PCM data or offline mix |
| 27–31 | Officer movement, spacing and capture |
| 32–38 | Chapter images, decisions, service records and reply |

## Scope and art

The original Alder Brook Blender kit enters this preview through ArtPipeline/preview_kit.py. It samples each lower-detail triangle's material color and retains model dimensions in metres. The preview uses the dwelling, barn, smithy, loaded and empty wagon, crate, barrel, grain sack, stone wall, split rail, gate, end post and timber bridge. The depot, timber yard, horse, people, foliage and terrain are procedural stand-ins. Unreal's asset and material import is separate.

When enabled, the original village and wagon loops and five variants each of board and dirt steps are embedded as 48 kHz PCM. Their checksums are verified when building. The test host mixes them locally through Windows waveOut. It can run without an audio device.

This is a small mechanical slice. The defense uses an abstract pressure score, and officer movement represents presence and command. Background workers illustrate production activity. The wagon carries simulated inventory. Collision and crowd spacing are approximate, especially near bridge approaches, building edges and scenery. Strategic orders affect the personal band only. Independent support is a campaign process. This preview supplies no Unreal packaging or representative final-game performance evidence.
