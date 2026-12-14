# Alder Brook character import and playback

This is the Unreal 5.9 source path for the original Alder Brook militia kit. The kit is supplied separately. The offline validator accepts the character lane directory containing manifest.json, validation.json, the two skeletal FBXs, both LOD1 files, idle and walk FBXs and both 1024 px PNG maps. No generated Unreal packages are checked in.

## Verify without Unreal

From the project directory use PowerShell 7, Python 3.11+ and a 64-bit LLVM-MinGW clang++ compiler. Set $Kit to the absolute outputs/production-lanes/characters path and $Compiler to clang++.exe.

```powershell
.\ArtPipeline\Characters\Check-Cast.ps1 -Kit $Kit -Compiler $Compiler
.\ArtPipeline\Characters\Stage-Cast.ps1 -Kit $Kit -Action Import -WhatIf
```

The offline pass checks the manifest, Blender reimport hashes and binary FBX records using ArtPipeline/fbx_probe.py. It checks the 22 bone parent links, model triangles, normalized weight streams, UV and coat tile presence, frame spacing, loop closure and changing curves. It compares the C++ display with Village and the economy calculation, including labor scarcity, partial work, paused time and campaign reload. The Python import script is parsed only. Captures and compiler outputs belong outside source control.

## Import in Unreal

Use a fresh local project copy. Set $EngineRoot to the installed 5.9 directory and $Lease to the full shared work/gpu-production.lock path. Compile the current editor target first. The script does not install software or update existing content.

```powershell
.\Tools\Unreal.ps1 -Action Build -EngineRoot $EngineRoot -LockPath $Lease
$Cast = @{ Kit=$Kit; EngineRoot=$EngineRoot; LockPath=$Lease }
.\ArtPipeline\Characters\Stage-Cast.ps1 @Cast -Action Import
.\ArtPipeline\Characters\Stage-Cast.ps1 @Cast -Action Smoke
.\Tools\Unreal.ps1 -Action Play -EngineRoot $EngineRoot -LockPath $Lease
```

The import uses the editor Python commandlet, FbxImportUI and FBX factory with the process-local Interchange FBX flag disabled. It expects a vacant /Game/Revolutionary/Characters/AlderBrook. It first imports the officer with a new skeleton. The shorter jacket and both loops share the same skeleton. LOD1 enters each mesh through the skeletal mesh editor subsystem. The exporter bakes centimetres, so import scale is one. The ground pivot and toe direction are checked at runtime. The shader maps sRGB base color and linear ORM and adjusts the selected coat tile in material instances. Save happens after the importer checks names, skeleton, LOD counts and durations. Review Saved/Cast for a unique plan, log and receipt. An interrupted editor import can leave partial packages. Use a fresh copy for a retry.

The -VillageCastSmoke entry point requires a complete imported set, a single-node animation instance per visible figure and a switch to walking on the probe formation. It exits with REVOLUTIONARY_CAST_PASS on success. This NullRHI check cannot verify rendered poses. Test -VillageBlockout separately to force stand-ins. The original -VillageSmoke remains a chapter test. The cook directory in Config/DefaultGame.ini keeps the dynamically loaded assets.

## Visual review

Verify two clothing cuts and four presentations. Patriots use the short brown jacket, officers the indigo long coat, the British formation a red variation of that long coat, and civilian workers a green variation of the short jacket. These are visual assignments for a fictional scene. They are neither distinct historical uniforms nor additional custom rigs. Check the material switches after a cook, including the atlas V orientation. Look for 180–182 cm standing height, grounded feet, visibly different loop phases, no new motion under a held modal or tactical pause, and no duplicate body at the officer camera. Check both LOD distances and facing on east-west travel.

Active civilians represent actual assigned job seats. The starting village has six farmers, four lumber workers and four artisans. The shared economy allocator chooses the occupied seats in building order. The next-second workshop output is computed on copied inventory so unpaid artisan seats wait. Houses provide no jobs. Paths are short, illustrative walks along each frontage, with deterministic pauses. They do not add production or new persistent citizens. The British contingent visualizes the existing abstract defense. Travel uses one 96 cm stride per walk cycle. There is no run clip, task-specific performance, collision solution, foot IK or measured crowd-performance claim.

## API references

The pipeline follows Epic's [FBX import options](https://dev.epicgames.com/documentation/unreal-engine/fbx-import-options-reference-in-unreal-engine) and [Interchange feature flags](https://dev.epicgames.com/documentation/unreal-engine/importing-assets-using-interchange-in-unreal-engine). The available [skeletal mesh editor subsystem](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SkeletalMeshEditorSubsystem) and [component API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/USkeletalMeshComponent?application_version=5.8) references currently expose 5.8 signatures. Generated Python properties, C++ and UHT must be verified against the installed 5.9 build before sign-off.
