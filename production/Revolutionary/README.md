# Revolutionary 0.6 | After the Crossing

**Playable on Windows** with the separate ReturnFare.exe from the preview archive. It uses OpenGL and the same portable C++ simulation. [Preview controls and limitations](Preview/README.md) describe the running version.

Version 0.6 brings the shipped Neon recovery choices into this native simulation: withdrawal, occupation, separate carried camp stores, exhausted-camp work, a timed return to the crossing and paid repairs. Occupied village production and wagon progress stop while independent commands retain their own clocks and stores. Remaining carried goods return once after recapture. The new ALDER2 record preserves recovery, identities, allocations and interrupted timers; ALDER1 remains readable. The Windows preview uses a separate ReturnFare-v2 save and leaves its prior v1 save untouched.

**Unreal source** targets **5.9** for Win64 production, with **5.8** accepted for compatibility. The engine, MSVC and Windows SDK were unavailable on the build machine. No Unreal compilation, Play In Editor session, editor import, cook or packaged game has been verified. Engine-independent suites and a Windows rendering smoke test passed.

## Start with the simulation

Use PowerShell 7 from this folder with 64-bit LLVM-MinGW and Python on PATH. Tested with clang 23.1.7. This also builds a self-contained, silent Windows preview with procedural stand-ins. A coordinated build should set $Lease to the absolute path of the shared work/gpu-production.lock file.

```powershell
$Compiler = (Get-Command clang++.exe).Source
.\Tools\Test-Portable.ps1 -Compiler $Compiler
python -B .\Schemas\validate.py .\Schemas\interrupted.sav .\Schemas\succession.sav
.\Preview\Build.ps1 -Compiler $Compiler -Output .\Preview\Generated\Village.exe
```

The graphics check requires a Windows desktop with OpenGL. Supply the lease path and use an empty capture directory. The coordinated project uses one lease across all GPU work. Outside that workspace, set $Lease to a path in an existing shared folder before running these scripts.

```powershell
.\Tools\Smoke.ps1 -Exe .\Preview\Generated\Village.exe -Evidence .\Saved\Frames -LockPath $Lease
```

The playable archive embeds 13 Alder Brook models and 12 original PCM sounds. The editable kit and audio bank are separate team exports. Rebuild with the optional -Kit and -Audio inputs in [Preview/README.md](Preview/README.md). The preview uses its own save location and one slot. The Unreal host uses a two-slot journal. Keep these and the Godot reference saves separate.

## Unreal build path

Set $EngineRoot to the installed directory containing Engine (UE 5.9 for production or UE 5.8 for compatibility), $CacheRoot to a writable high-capacity folder, and $Lease as above. Ensure Visual Studio C++ (`Desktop development with C++` + Windows 10/11 SDK) AND the **`.NET Framework 4.8 SDK` / Targeting Pack** (plus `.NET 8+ SDK` for `UnrealBuildTool`) are installed. Check the [Epic installation guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine) and [Visual Studio setup](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine) for the chosen engine patch.

```powershell
$UE = @{ EngineRoot = $EngineRoot; LockPath = $Lease; CacheRoot = $CacheRoot }
.\Tools\Unreal.ps1 @UE -Action Plan
.\Tools\Unreal.ps1 @UE -Action Smoke
.\Tools\Unreal.ps1 @UE -Action Play
```

Plan only inspects the selected engine files. Smoke builds RevolutionaryEditor, launches the Entry map with NullRHI, checks scene creation and a scripted campaign loop, and requires exit code zero and REVOLUTIONARY_SMOKE_PASS in a fresh log. Play builds and opens the windowed editor game. Tools/Release contains the separate packaging preflight and verification scripts. Offline release tests use simulated build tools.

The Unreal controller creates the stage at runtime with engine primitives as fallbacks. See [ArtPipeline](ArtPipeline/README.md) for manifest checking and editor imports. Keep the simulation in metres at 20 Hz. Only WorldPoint converts locations to centimetres, and imported assets use their authored scale. The depot sits at (0,0), the bridge at (38,0) and the camp at (56,0).

In the Unreal source, right-click sends a courier, C rallies at the crossing and B starts the defense. From command view, Tab enters the lieutenant's view and Q enters the sergeant's. Tab returns to command. WASD moves the camera or officer. P opens the company and council. F5 saves, F9 restores and left Shift plus F9 selects the previous generation. These bindings differ from the Windows preview.

## Scope and checks

The personal band has 100 living places. Commissioned groups make their own decisions. The 5,000-person total remains a later scale target. The defense uses an abstract score. Tests inject permanent casualties to exercise retained identities, succession and valid saves. The current defense does not generate permanent deaths.

The ten portable test programs cover the village, stress, desk, generals, casualties, story, interface, carried inventories and recovery. On this Windows PC they passed with LLVM-MinGW. The 128 chapter paths passed 3,859 checks, the updated original interface 7,478, carried inventories 126, recovery rules 9,872 and recovery interface 9,776. Recovery tests exercise all 80 paid paths and exceptional states; the interface checks include 64 keyboard and 64 pointer paths. The Windows host also passes its CPU recovery checks and a leased OpenGL smoke with sixteen actual 1600 by 900 buffers. These checks do not establish Unreal execution or a performance target.

The optional Unreal cast integration projects persistent personal identities, authored character outfits and work seats from the actual economy. Its portable projection passed 12,543 checks including occupation; eight character asset inputs passed offline validation. Import, animation and rendering inside Unreal remain unverified. See [the cast integration](ArtPipeline/Characters/README.md).

The chapter interface in the Unreal source starts with Enter. Use N for petitions, I for records, Q and E to select a nominee, 1 or 2 to decide, and Y to request aid. The interface uses text and shapes. The paintings, PCM bank and rendered OpenGL preview have separate integration paths. Test the editor with **Revolutionary.Campaign.ReturnFare** when the engine is installed.

## Source assets

The chapter's original fiction and 24 founding profiles are in Campaign. Check the data with `python Campaign/validate.py`, then regenerate the shared header with `python Campaign/generate_story.py`. The still illustrations were made through Gemini Neon and Nano Banana for this game and are embedded as JPEG resources in the Windows preview.

[Build the Blender kit](../../art/README.md) for the optional model input. To build the optional sound bank, run the following commands from this folder with Node and Python installed. The included generator uses seeded synthesis and no external audio. The verifier checks all 31 sounds. The preview embeds the 12 village, wagon and movement samples.

~~~powershell
New-Item -ItemType Directory -Force Local/Audio
Copy-Item Audio/*.py -Destination Local/Audio
node Audio/render.mjs Local/Audio
python -B Local/Audio/verify.py
./Preview/Build.ps1 -Compiler $Compiler -Kit $Manifest -Audio Local/Audio/Waves -Output Local/ReturnFare.exe
~~~
