# Revolutionary · The Return Fare

Extract the ZIP and run **ReturnFare.exe**. This separate Windows OpenGL preview runs the portable C++ game logic shared with the Unreal project. It has its own controls and saves. The longer *After the Crossing* story is in the Godot 0.5 build.

## A first playthrough

1. Press **Enter**. Add a farm with **1**. Visit **N** and choose a response with **1** or **2**. Your choices change supplies, public support and individual loyalties.
2. Recruit with **R** or **T**, settle the wage petition and decide the return fare. **I** shows each companion’s portrait, background and appointment options. Keep both field offices filled.
3. Close the journal. Watch the wagon reach camp. Press **N** to decide how the families get home. If you let them use the road, close the journal for 12 simulation seconds.
4. **C** calls your company to the bridge. **B** begins the 45-second defense. Earn 60 points through presence, supplies and help. The wagon waits during this fight. After a loss, use **X** to restore the supply road, **K** to collect supplies at camp, then **C** and **B** to try again. F1 shows what is in camp and what travels with the company.
5. After victory, **N** opens the repairs. At supper use **Q** and **E** to review a nominee and the six departing companions. Choose whether to commission them. **Y** asks the new general for help. They can refuse. **F5** saves in the field and **F9** loads.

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
| F5, F9 | Save or load one slot at `%LOCALAPPDATA%\Revolutionary\ReturnFare-v1.sav`. |

Saving checks a candidate round trip and writes a temporary file before replacing the single slot. Loading checks the full record before applying it and recenters the camera. The world's clock, officer identity, orders and cargo are authoritative. Camera pan, zoom, head orientation, open ledger and audio playback position are local presentation settings. The Godot save format remains separate.

## Build and check

Use a 64-bit LLVM-MinGW distribution with clang++ and windres. The optional art import uses Python and the adjacent ArtPipeline scripts. Run these commands from the Revolutionary directory after setting the three input paths. The Audio argument points to the original bank's Waves directory, with its bank.json sibling in the parent folder.

```powershell
.\Preview\Build.ps1 -Compiler $Clang -Kit $Manifest -Audio $Waves -Output .\Preview\Generated\Village.exe
$check = Start-Process -FilePath .\Preview\Generated\Village.exe -ArgumentList '--smoke' -WorkingDirectory .\Preview\Generated -WindowStyle Hidden -PassThru -Wait
if ($check.ExitCode -ne 0) { throw "Preview smoke exit $($check.ExitCode)" }
```

The kit and audio arguments are independent options. Omitting the kit builds with procedural substitutes throughout. Omitting audio gives a silent build. Only the executable is needed to run. Keep generated resources, local paths and binaries outside source control. Respect the shared GPU lease during renderer checks.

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
