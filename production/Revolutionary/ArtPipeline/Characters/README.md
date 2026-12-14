# Alder Brook character import and playback

This is the Unreal 5.9 source path for the original Alder Brook militia kit. Build a fresh five-skin kit with the [Blender sources](../../../../art/characters/README.md). The offline validator accepts the character lane directory containing manifest.json, validation.json, five skeletal FBXs, their five LOD1 files, idle and walk FBXs and both 1024 px PNG maps. No generated Unreal packages are checked in.

## Verify without Unreal

From the project directory use PowerShell 7, Python 3.11+ and a 64-bit LLVM-MinGW clang++ compiler. Set `$Compiler` to the path of `clang++.exe`.

```powershell
$Kit = (Resolve-Path '../../art/characters/build').Path
.\ArtPipeline\Characters\Check-Cast.ps1 -Kit $Kit -Compiler $Compiler
.\ArtPipeline\Characters\Stage-Cast.ps1 -Kit $Kit -Action Import -WhatIf
```

The offline pass checks the manifest, Blender reimport hashes and binary FBX records using ArtPipeline/fbx_probe.py. It checks the 22 bone parent links and bind matrices, named mesh identities, model triangles, normalized weight streams, UV and coat tile presence, frame spacing, loop closure and changing curves. It compares the C++ display with Village and the economy calculation, including labor scarcity, partial work, paused time and campaign reload. This offline pass parses the Python importer without launching the editor. Captures and compiler outputs belong outside source control.

## Import in Unreal

Use a fresh UE 5.9 project copy. Start with the [kit and ground guide](../README.md) for the full village. If the editor target is already built, skip the build line. The environment variables below identify the engine root and the shared GPU lock file.

```powershell
$ue = @{ EngineRoot = $env:UE_ROOT; LockPath = $env:REV_GPU_LOCK }
./Tools/Unreal.ps1 @ue -Action Build
./ArtPipeline/Characters/Stage-Cast.ps1 @ue -Kit $Kit -Action Import
./ArtPipeline/Characters/Stage-Cast.ps1 @ue -Kit $Kit -Action Smoke
./Tools/Unreal.ps1 @ue -Action Play
```

The import runs the editor Python script with offscreen D3D11 rendering and the standard FBX factory. It disables Interchange FBX for that process. It expects a vacant /Game/Revolutionary/Characters/AlderBrook. It first imports the officer with a new skeleton. The shorter jacket, all three civilian variants and both loops share the same skeleton. LOD1 enters each mesh through the skeletal mesh editor subsystem. The exporter bakes centimetres, so import scale is one. Runtime checks inspect the skeleton, LOD count and toe direction. Inspect ground contact visually. The shader maps sRGB base color and linear ORM and adjusts the selected coat tile in material instances. Save happens after the importer checks names, skeleton, LOD counts and durations. Review Saved/Cast for a unique plan, log and receipt. An interrupted editor import can leave partial packages. Use a fresh copy for a retry.

## Character identities and staging

The original meshes remain SK_RV_Officer, SK_RV_Militiaman and SK_RV_Civilian. The two additional assets are SK_RV_EnochPike and SK_RV_ReubenFiske. Each has an authored _LOD1 FBX. The importer reads 14 files into 11 Unreal packages. The result comprises five skeletal meshes, one skeleton, two textures, one material and two animation sequences. The remaining exports in the source kit serve other tools.

When updating an existing content set, import in a fresh project copy with the AlderBrook target empty. Keep the old content available until the new import receipt and runtime smoke checks pass. Move the complete checked AlderBrook package set together to keep the original references intact. Do not overlay two independent skeletons.

The prior kit passed the Unreal 5.9 import and smoke path. Verify each new kit separately. Smoke uses `-VillageCastSmoke -NullRHI` to check animation instances and walking, with `REVOLUTIONARY_CAST_PASS` as the success marker. Use actual rendered captures to inspect faces. Compare Enoch (civilian 73) and Reuben (75) during travel, relief and return. The same resident should remain recognizable when changing a workplace or reloading a save.

## Visual review

Verify three clothing cuts and four presentations. Patriots use the short brown jacket, officers the indigo long coat, the British formation a red variation of that long coat, and civilian workers a dyeable waistcoat with an apron and rolled sleeves. These are visual assignments for a fictional scene. All four looks use the same fictional rig. Check the material switches after a cook, including the atlas V orientation. Look for approximately 180 cm standing height, grounded feet, visibly different loop phases, no new motion under a held modal or tactical pause, and no duplicate body at the officer camera. Check both LOD distances and facing on east-west travel.

Active civilians represent actual assigned job seats. The starting village has six farmers, four lumber workers and four artisans. The shared economy allocator chooses the occupied seats in building order. The next-second workshop output is computed on copied inventory so unpaid artisan seats wait. Houses provide no jobs. Named workers travel to a new workplace before contributing to production. Local steps and pauses illustrate their tasks. The British contingent visualizes the existing abstract defense. Travel uses one 96 cm stride per walk cycle. Work poses use the same skeleton with procedural arm movement. There is no dedicated run clip, finger rig or foot IK.

## API references

The pipeline follows Epic's [FBX import options](https://dev.epicgames.com/documentation/unreal-engine/fbx-import-options-reference-in-unreal-engine) and [Interchange feature flags](https://dev.epicgames.com/documentation/unreal-engine/importing-assets-using-interchange-in-unreal-engine). The available [skeletal mesh editor subsystem](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SkeletalMeshEditorSubsystem) and [component API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/USkeletalMeshComponent?application_version=5.8) references currently expose 5.8 signatures. The verification above records the actual 5.9 importer and runtime results. Repeat the import and smoke test in a separate project copy when checking UE 5.8 compatibility.
