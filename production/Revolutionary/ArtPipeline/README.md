# Alder Brook art pipeline

Run the commands below from the directory containing `Revolutionary.uproject`. Use Python 3.11 or newer for offline work. The scripts use the standard library. They accept the project’s own Blender kit, schema `revolutionary.alderbrook.1`. The binary FBX reader targets this flat, static export format specifically.

## Check the kit before importing

```powershell
python -B ArtPipeline/check.py
$manifest = (Resolve-Path '..\..\..\outputs\blender-kit\manifest.json').Path
python -B ArtPipeline/check.py $manifest
```

For a relocated source tree, point `$manifest` at the kit’s actual `manifest.json`. Keep its sibling `FBX`, `LOD1`, `Textures` and `validation.json` together. The no-argument command runs ten synthetic tests. Supplying a manifest reads the FBX vertex and polygon streams, transforms, UV tile range, material names and collision node names. It checks SHA-256 values and PNG dimensions, chunk integrity and decompressed length for the three 4096 × 4096 atlases. When a Blender report is present, selected files must match its passing hashes. A missing report is explicitly reported. The source kit's Blender reimport report covers topology, per-corner UVs and hull convexity separately.

## Prepare a reviewed import

```powershell
New-Item -ItemType Directory -Force Saved | Out-Null
$plan = Join-Path (Resolve-Path Saved).Path ("ArtPlan-" + [guid]::NewGuid() + ".json")
python -B ArtPipeline/check.py $manifest --plan $plan
if ($LASTEXITCODE -ne 0) { throw 'Art preflight failed' }
Get-Content -LiteralPath $plan -Raw
```

The JSON records **local absolute paths**. Keep it in the ignored Saved directory. It is regenerated and compared with the supplied file inside the editor so a stale or edited plan fails before import. Plans never overwrite existing files. For a smaller first trial, add `--kit-name Trial01 --asset SupplyWagon --asset TimberBridge` when generating the plan. Only the default `Kit` name targets the game's normal mesh lookup paths. Use a separate name for trials so the shared atlas and first draft stay isolated.

## Unreal Editor stage

Build the project’s editor target first. Enable Python Editor Script Plugin and Editor Scripting Utilities. Use the standard FBX importer. The script checks `Interchange.FeatureFlags.Import.FBX` before creating assets. Epic documents this optional Interchange FBX path as experimental. Texture imports can still use Interchange.

Point `$env:UE_ROOT` at the directory containing the engine’s `Engine` folder. The wrapper creates a fresh plan, acquires the production GPU lease, runs the editor with a null renderer, restores the previous process environment and verifies the result. In another checkout use the absolute path to the shared production lock. An occupied lock is never cleared by the importer.

```powershell
$lockPath = Join-Path (Resolve-Path '..\..').Path 'gpu-production.lock'
./ArtPipeline/Stage.ps1 -EngineRoot $env:UE_ROOT -Manifest $manifest -LockPath $lockPath -KitName Trial01 -Asset SupplyWagon,TimberBridge
# After inspecting the trial, stage all assets at the default paths.
./ArtPipeline/Stage.ps1 -EngineRoot $env:UE_ROOT -Manifest $manifest -LockPath $lockPath
```

Add `-WhatIf` to run only the offline checks with the specified selection. This mode accepts a placeholder engine path, takes no lease and writes no plan or packages.

For a live import the wrapper requires exit code 0 and a **new** `Saved/KitImport-<uuid>.json` matching the expected manifest digest and mesh list. Look for `REVOLUTIONARY_KIT_SAVED` in the log. The script requires vacant asset directories in the content tree and registry. It forbids replacement, validates every mesh before explicit saves, then checks for saved packages. Engine work is not transactional. If an import fails, inspect the logs and any partially created packages in that kit folder. Use a new kit name for a retry. Nothing is automatically deleted.

### Binding and placement

* Source nodes use `SM_RV_<ID>` and `UCX_SM_RV_<ID>_<nn>`. Unreal object paths use `/Game/Revolutionary/Kit/<ID>/SM_<ID>.SM_<ID>`. The commandlet checks for the exact result.
* Blender uses metres, −Y forward and +Z up. The intended Unreal mapping in cm is `100 × (−Y, −X, Z)`. The FBX importer converts scene units with uniform scale 1. Keep actor scale at 1. The check computes expected dimensions and signed center relative to the pivot independently from the manifest. It rejects differences larger than 1 cm or 0.2%, whichever is larger.
* The bridge's deck center is at grade. Its ends are at ±500 cm on the intended Unreal X axis. The rail opening is 300.4 cm wide. The wagon is 202.4 cm across and its pivot sits under the bed, 109 cm behind the bounds center. Verify the tongue faces +X. The fence, wall and gate start at a socket and extend 300 cm toward −Y. Use the pivot convention on each asset. Do not recenter the mesh to its bounding box.
* The two authored LODs must have decreasing triangle counts, each within 1% of the corresponding source, UVs, one named slot and the expected LOD0 UCX count. Automatic collision is disabled. Walk the bridge and test the gates, entryways and hulls in Unreal before relying on them in play.
* The shared `Atlas/M_RV_AlderBrook` material uses sRGB base color, a linear normal sample with the green channel flipped from OpenGL, and linear ORM channels for occlusion, roughness and metallic. Blender's procedural ember emission and reduced normal strength are not reproduced. Check shading, facing, LOD transitions and collisions from both viewpoints after a successful import. A null renderer cannot validate the appearance.

## Optional Windows preview

```powershell
python -B ArtPipeline/preview_kit.py $manifest Preview/Generated/Kit.h
```

This tool checks the same source kit and exports C++17 `alder::Tri` arrays for the preview’s separate renderer. It retains Blender XYZ metre coordinates, original pivots, triangle winding and IDs. It takes 121 interior samples per trim cell from the real base-color map and computes one flat sRGB color for each cell. It excludes UCX geometry, normal and ORM shading. The preview can compile with its original blockout when the header is absent or `PREVIEW_BLOCKOUT` is defined. An identical rerun succeeds. The script refuses to overwrite a different file.

### Provenance and license

The source manifest identifies these models and textures as original procedural work by the Revolutionary Blender team. The generated header derives its geometry and colors from those same assets and carries their manifest digest. Keep the source kit’s attribution, provenance and applicable project license with any redistribution. The conversion adds no third-party art or separate license grant. The concept image and Blender executable are outside this export.

## Verification record

The 13-asset kit on December 13, 2026 passed offline checks with Python 3.14.7. The 26 FBX files match the Blender 4.5.17 LTS reimport report. Counts across one of each asset were 102,096 LOD0 triangles, 11,940 LOD1 triangles and 61 UCX meshes. All ten isolated tests passed. Full plan generation and replay succeeded. The preview header was regenerated and compared byte for byte. The PowerShell wrapper passed a `-WhatIf` run for the bridge and loaded wagon.

| Artifact | SHA-256 |
| --- | --- |
| manifest.json | `bee271b6d086b8b1d1dcf8b986d7014e6085e385bdafb49a79d7d18b319a3bb6` |
| validation.json | `9e02870300af6003cb02e1c633796c2ae62834b5c74a1cf5c4dbba1566384f9e` |
| Preview/Generated/Kit.h | `7b209db36bae01caeb3f65a30df38728e6df4eb8be08c72b09094a4188acc178` |

**Editor verification is pending.** The Python sources compile as Python syntax. The Unreal-specific entry point, actual package creation, facing, collisions, LOD transitions, material graph compilation and cooked asset references still require Unreal Editor. The target is UE 5.9. Where a versioned Python API page could not be retrieved for 5.9, the implementation used Epic's published 5.7 signatures.

Epic describes the [Python commandlet](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python), [FBX static mesh conventions](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-static-mesh-pipeline-in-unreal-engine) and [Interchange behavior](https://dev.epicgames.com/documentation/en-us/unreal-engine/importing-assets-using-interchange-in-unreal-engine). The editor adapter follows [AssetImportTask](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AssetImportTask?application_version=5.7), [FBX scene conversion](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/FbxStaticMeshImportData?application_version=5.7), [static mesh inspection and LOD import](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StaticMeshEditorSubsystem?application_version=5.7) and [material graph editing](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialEditingLibrary?application_version=5.7).

