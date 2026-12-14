# Original seated wagon driver

`generate.py` authors a fictional May 1775 teamster, short work coat, waistcoat, neckcloth, folded felt hat, modeled face/ears/fingers, worn boots, bench and footboard. Geometry and colors are original procedural work; no external meshes, textures or account data are required. The single static mesh has named vertex groups for editable parts in `Teamster.blend`. This is decorative seated art, not a new persistent citizen, skeletal character or animation.

The generated set contains `SM_RV_Teamster.fbx`, `Teamster.blend` and `manifest.json`. It has 10,380 triangles, 5,384 vertices, one material, original `UVMap`, two additional pigment UV layers and opaque `Color` data on Blender's FLOAT_COLOR/CORNER domain. Skin, cloth, leather, brass and wood use authored colors stored both as vertex colors and explicitly in the pigment UVs. Tiny modeled features are intended for close views but still need in-engine camera assessment. No textures, LODs, collision, navigation data or bones are supplied.

## Wagon placement

The existing wheelwright wagon travels toward Blender -Y, imported as Unreal +X. Authoring converts logical `(forward,right,up)` to Blender `(right,-forward,up)` and exports with the same `-Y` forward, Z-up, metric FBX settings as the cart. The final Unreal driver uses **the same ground-under-bed origin, heading and deck-height offset as the wagon, scale 1, no extra translation or yaw**. Import Uniform Scale is 1 with scene and unit conversion; do not multiply scale by 100 again.

The original cart has a front headboard at forward 1.30 m and no driver bench. This asset adds a narrow projecting bench, with its top at 1.5225 m. It clears the original front stacked crates. The footboard is at forward 1.86 m, spans only ±0.25 m laterally and has its top at 0.925 m. Forward boot geometry stays within ±0.20 m where forward ≥1.88 m, preserving the draft-team clearance agreed with its motion owner. Bench supports attach near the original frame. Do not add another bench at runtime.

| Anchor | Forward X | Right Y | Height Z |
| --- | ---: | ---: | ---: |
| Left rein grip | 1.84 | -0.16 | 1.98 |
| Right rein grip | 1.84 | 0.16 | 1.98 |
| Seat top center | 1.49 | 0 | 1.5225 |
| Left boot contact | 1.92 | -0.14 | 0.925 |
| Right boot contact | 1.92 | 0.14 | 0.925 |

All table values are local stage metres. These are attachment references for the existing reins; the mesh does not create a second set of reins. The complete imported bounds are approximately X 131.808–207.000 cm, Y -56.000–56.000 cm, Z 82.332–254.500 cm. The low bound belongs to the footboard braces, not the soles. No part of this asset should be grounded independently from its wagon.

## Generate on CPU

From `production/Revolutionary`, set `$Blender` to Blender 4.5+ and `$Output` to a fresh absolute directory outside source control:

```powershell
$Script = (Resolve-Path ./ArtPipeline/Teamster/generate.py).Path
$ArgsList = @('--background','--factory-startup','--threads','2',
    '--python-exit-code','1','--python',('"'+$Script+'"'),'--','--output',('"'+$Output+'"'))
$Run = Start-Process -FilePath $Blender -ArgumentList $ArgsList -WindowStyle Hidden -Wait -PassThru
if ($Run.ExitCode -ne 0) { throw 'Teamster generation failed.' }
```

Existing named outputs are refused. Blender validates finite geometry and colors, nonzero triangular faces, outward component winding, closed and oppositely oriented edge pairs, opaque alpha, one material, UVs, seated bounds and forward boot clearance. The edge check also covers the corrected bottom end-cap winding. It reimports the actual FBX and checks triangle count and bounds within 1 mm before writing the final hash manifest and `TEAMSTER_PASS`. The editable blend is saved before reimport. Generation performs no rendering or GPU work. The corrected set passed these checks on Blender 4.5.17 LTS. FBX metadata can vary between export runs; keep the matching manifest.

## Import into a fresh Unreal project copy

Use a built UE 5.9 editor project with Python scripting available. Set `$EngineRoot`, `$ProjectDir`, `$Lease` (the shared GPU lock file), and `$Output` (generated files directory) to absolute paths:

```powershell
./ArtPipeline/Teamster/Stage-Teamster.ps1 -EngineRoot $EngineRoot -LockPath $Lease -ProjectDir $ProjectDir -MeshRoot $Output
```

This is an editor operation and must run under the shared GPU lease. It uses the standard FBX factory, Replace vertex colors and imported normals. It creates only `/Game/Revolutionary/Characters/Teamster/M_RV_Teamster` and `SM_RV_Teamster`; occupied names are refused. The opaque material reconstructs linear RGB from the two pigment UV channels with roughness 0.82, independently of the vertex-color buffer. It has no emissive fill or global material changes. Automatic collision is disabled. The integration owner should disable collision and navigation relevance on the attached component.

Before any import, the script checks source identity, checksum, scale, anchors and the Blender round-trip marker. Before saving it checks exact object name, one material slot, UVs, zero simple collisions, exact triangle count and all six bounds against the manifest in centimetres (0.1 cm tolerance). Bounds include position, so a wrong forward axis or recentered pivot fails. The unique JSON receipt under `Saved/Teamster` records engine version, identities, source hash, triangles, bounds and hand anchors. Staging requires the receipt, success log marker and both saved `.uasset` files. An interrupted import can leave partial packages: retry in a fresh project copy, never overwrite or delete another import.

The Blender export and the shaded revision's UE 5.9 import receipt are verified. A separate two-thread CPU preview was visually inspected. Offline source-plan checks reject altered geometry bytes, incorrect identities, units, pivots, axes, hashes, budgets, rein anchors and malformed metadata. The import receipt confirms three UV channels, exact bounds and triangle count, one material and zero simple collisions. Final material appearance, both loaded/empty wagon fits and moving reins/ground contact require visual review in the packaged game.

## Check the export against an Unreal receipt

Set `$Output` to the final exported directory and `$Receipt` to the exact JSON produced by the successful import. From `production/Revolutionary`, use Python 3.8+:

```powershell
python -B ./ArtPipeline/Teamster/check_export.py --meshes $Output --receipt $Receipt
if ($LASTEXITCODE -ne 0) { throw 'Teamster export/receipt audit failed.' }
```

This standalone standard-library checker performs no generation, import or rendering. It verifies the actual FBX SHA-256 against both JSON files, parses the single mesh's vertex and triangle streams, checks material/UV/opaque face-corner color data, and evaluates the supported FBX transform to compare bounds with the manifest within 1 mm. It checks the Blender-to-stage axis conversion and all six imported centimetre bounds within 0.1 cm, including position relative to the wagon origin. Exact hand, seat and boot reference anchors, asset identities, triangle counts and the receipt's zero simple-collision count must agree. Duplicate JSON keys, non-finite data, unsupported versions and stale or malformed records fail.

Success prints `TEAMSTER_EXPORT_PASS` and exits 0; failure prints `TEAMSTER_EXPORT_REJECT` and exits 1. The final export and the UE 5.9 receipt passed, reporting 10,380 triangles and 5,384 vertices. The checker passed 61 focused controls using altered copies, including mutually altered JSON bounds/counts that disagree with the actual FBX, modified bytes, wrong anchors, malformed input and CLI exit status. Originals remained unchanged. This verifies recorded import observations and declared attachment anchors; it does not inspect `.uasset` contents, authenticate receipts or prove live rein contact, placement or visual quality.

## Explicit pigment UV revision

The first Unreal haul frame showed a washed-out driver despite the exported vertex colors. The shaded revision preserves positions, indices, original channel 0 UVs, bounds and anchors, and adds `PigmentRG` at channel 1 and `PigmentB` at channel 2. Blender stores **linear** `(R,G)` in channel 1 and `(B,0)` in channel 2, per corner. After Unreal's FBX V inversion, the material reconstructs `float3(UV1.x, 1-UV1.y, UV2.x)` using Texture Coordinate, Component Mask, OneMinus and AppendVector nodes. Do not add another sRGB conversion or use vertex RGB as the shader source. The palette now gives skin warmer medium tones and the hat deep green-charcoal felt rather than tan. Vertex colors remain for editing and other importers.

The shaded export was written separately, leaving previous outputs intact. Its actual FBX has three UV layers, and every decoded pigment corner matches the manifest's five-decimal linear RGB hash. Blender reimport checks all layers and ranges. Before a new Unreal import, run:

```powershell
python -B ./ArtPipeline/Teamster/check_export.py --meshes $Output --source-only
```

This prints `TEAMSTER_SOURCE_PASS` and explicitly states that no receipt was checked. After staging, use `--receipt $Receipt` as above. The updated importer requires three channels and records the pigment contract in its new receipt; the shaded revision has a matching verified UE 5.9 receipt. Earlier one-channel receipts remain auditable against their matching earlier exports, but cannot verify the shaded revision. A fresh destination is still required; the old imported material will not automatically gain this shader graph. A successful receipt establishes import consistency, not a visual-quality or performance result.
