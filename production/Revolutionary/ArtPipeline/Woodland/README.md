# Original May woodland

`generate.py` builds seven deterministic, original static meshes for the Alder Brook village. Deciduous crowns use overlapping asymmetric, lobed canopy volumes, tapered branching and hundreds of small folded terminal leaves; pine boughs combine dense tapered masses with jagged needle sprays. The palette represents honey-green May foliage, darker olive undersides, pale new growth, weathered bark and subdued stone. Canopy geometry uses irregular rings and closed tapered facets, with no sphere primitives. No downloaded meshes, image textures, external libraries or generated-image geometry are used. These are stylized authored assets, not botanical survey models.

Run from `production/Revolutionary` with Blender 4.5 or later. Set `$Blender` to the executable and `$Output` to a fresh directory outside the repository. On Windows, a background process should use `Start-Process -WindowStyle Hidden` and wait for completion. The generator performs no rendering and needs no GPU.

```powershell
$Generator = (Resolve-Path ./ArtPipeline/Woodland/generate.py).Path
$ArgsList = @('--background', '--factory-startup', '--threads', '2',
    '--python-exit-code', '1', '--python', ('"' + $Generator + '"'),
    '--', '--output', ('"' + $Output + '"'))
$Process = Start-Process -FilePath $Blender -ArgumentList $ArgsList -WindowStyle Hidden -Wait -PassThru
if ($Process.ExitCode -ne 0) { throw 'Woodland generation or validation failed.' }
```

Existing named FBXs are refused. A successful run writes `WOODLAND_PASS`, seven FBXs, an editable `Woodland.blend`, and `manifest.json` with file hashes, exact bounds and round-trip verification. The blend contains separate objects at their export origins; Oak is initially visible and the others can be shown through the Outliner. Keep generated binaries and manifests outside source control.

| ID and FBX | Height | Widest horizontal dimension | Triangles |
| --- | --- | --- | --- |
| Oak.fbx | 9.4 m | 6.7 m | 6,070 |
| Maple.fbx | 9.0 m | 5.9 m | 6,070 |
| Pine.fbx | 12.0 m | 5.9 m | 6,788 |
| Shrub.fbx | 1.2 m | 1.65 m | 528 |
| Grass.fbx | 0.35 m | See manifest | 36 |
| Reed.fbx | 0.75 m | See manifest | 112 |
| Stone.fbx | 0.46 m | 0.84 m | 80 |

Grass uses nine closed folded blades in olive and muted gold, with no repeated white flower. Reeds share the warmer olive/gold palette. Stone is an irregular partly faceted volume; bury its base slightly when dressing the ground.

## Scale, materials and import contract

- Geometry is authored in metres, with Z up and the base origin at `(0,0,0)`. Objects have identity transforms. The lowest vertex is at ground level; UVs are planar face projections in `UVMap` and may tile beyond 0–1.
- FBX export matches the village kit: `global_scale=1`, `apply_unit_scale=True`, `apply_scale_options='FBX_SCALE_NONE'`, `axis_forward='-Y'`, `axis_up='Z'`. Blender scene `scale_length` is 1. Use the normal UE scene/unit conversion with **Import Uniform Scale 1**, not another factor of 100. Oak should be 940 cm tall and Pine 1,200 cm. Verify this in the UE importer.
- Each object has exactly one material slot, `Woodland_VertexColor`. The `Color` attribute is `FLOAT_COLOR` on Blender's `CORNER` domain, equivalent to per-face-corner colors. Its stored RGB values are linear, derived from the authored sRGB palette; alpha is always 1. FBX exports with `colors_type='SRGB'`. Import vertex colors using **Replace**, and use the UE Vertex Color RGB in the opaque material. Do not add an extra manual sRGB/gamma conversion without checking the import result.
- Each facet varies subtly in color, with slightly lighter upward growth. Leaves and sprays are geometry, with no opacity masks or texture alpha. No skeleton, animation, wind deformation or LOD chain is supplied. The importer and UE material belong to the integration owner; this generator does not alter them.
- These meshes are **static decorative art**. Disable automatic collision generation on import, use no collision on placed foliage, and disable navigation relevance. No `UCX` objects or gameplay colliders are exported. Do not use decorative trunks, plants or stone as simulation actors, inventory owners or pathfinding obstacles. Shared static-mesh instancing is appropriate for repeated placements.

## Verification

The generator normalizes each closed component to outward winding using signed volume and drops zero-area tip faces. It checks finite positions, nonzero triangle areas, explicit triangle budgets, ground-level bounds, UV presence, one material, complete face-corner color data, finite colors in 0–1 and opaque alpha. It then re-imports every exported FBX into a fresh Blender scene and verifies triangle counts, material/UV/color contracts and bounds within 1 mm. The editable blend is saved before this check.

The first verified set was generated with Blender 4.5.17 LTS, in background mode on CPU. All seven exports passed. Geometry and palette are deterministic for the fixed seeds; FBX file metadata may differ between Blender versions or export times. Regenerated exports therefore need their own matching manifest and fresh import receipts.

The verified geometry normalizes every closed component's winding and removes zero-area pine tip faces. The second spring revision responds to the sparse crowns visible in the actual officer camera: each deciduous tree now combines 35 overlapping canopy masses across several heights with small terminal leaves, and Pine has 60 dense tapered bough masses. Darker lobed undercoats cover interior gaps while irregular tips preserve a leafy outline. This adds continuous opaque foliage instead of relying on widely separated leaf triangles. The original tiny flower has been replaced by additional grass blades, retaining 36 triangles.

The current spring set adds 35 overlapping, lobed canopy volumes to each broadleaf tree and 60 tapering bough masses to each pine. Nine olive and gold blades form a grass tuft. The first draft left too much sky visible through the trees. Each current model passed FBX re-import and independent dimension checks.

The Unreal importer uses the standard FBX path, explicit scene/unit conversion and Replace vertex colors. Its front-axis conversion can exchange X/Y bounds; this is a coordinate conversion, not a reason to multiply the scale again.

## Stage in Unreal

Use PowerShell 7 and a built Unreal 5.9 editor project with Python scripting enabled and `Interchange.FeatureFlags.Import.FBX=False` configured for the standard FBX importer. From this directory's parent project root, set `$EngineRoot` to the engine installation, `$ProjectDir` to the project directory containing `Revolutionary.uproject`, `$Output` to the generated meshes directory, and `$Lease` to the shared GPU lock file used by other project tools. Use absolute paths. Stage these jobs sequentially:

```powershell
./ArtPipeline/Woodland/Stage-Woodland.ps1 -EngineRoot $EngineRoot -LockPath $Lease -ProjectDir $ProjectDir -Job Surfaces
./ArtPipeline/Woodland/Stage-Woodland.ps1 -EngineRoot $EngineRoot -LockPath $Lease -ProjectDir $ProjectDir -Job Foliage -MeshRoot $Output
```

Staging launches a hidden editor through `Tools/With-GpuLease.ps1`, imports into `/Game/Revolutionary/Landscape/Woodland`, and writes unique job logs and receipts under `$ProjectDir/Saved/Woodland/`. It requires a successful process, the job's `RV_WOOD_PASS` log marker, the receipt and the named `.uasset` files. Surfaces creates `M_RV_Pasture`, `M_RV_Brook` and `M_RV_Daybreak`. Foliage creates `M_RV_Spring` and the seven `SM_RV_<ID>` meshes. The foliage material reads vertex colors, supports instancing and uses opaque geometry; imported meshes have no generated simple collision.

Both jobs refuse occupied destination names. Reuse a successful receipt when checking unchanged exports; to import another generated set, use a fresh isolated project copy rather than overwrite existing art. A failed job may leave partial content, so a new receipt name alone is not a clean destination. Each successful call prints its exact receipt path.

## Check exports against import receipts

`check_export.py` is a standalone, read-only Python 3.8+ checker with no external dependencies. Set `$FoliageReceipt` and `$SurfaceReceipt` to the exact JSON files printed by the two successful staging jobs. Do not pass wildcard paths.

```powershell
python -B ./ArtPipeline/Woodland/check_export.py --meshes $Output --foliage $FoliageReceipt --surfaces $SurfaceReceipt
if ($LASTEXITCODE -ne 0) { throw 'Woodland export/import receipt check failed.' }
```

The checker requires exactly seven manifest identities and exactly seven matching foliage records, regardless of order. It verifies every FBX's binary header and SHA-256 against both its manifest entry and same-ID receipt, exact imported triangle counts, the source material/color/UV/winding/round-trip contract, and all expected surface and foliage object identities. Missing, duplicate, stale, unknown or malformed records fail. JSON duplicate keys, non-finite measurements, wrong units, unsupported manifest schemas and exceeded triangle budgets also fail.

Imported dimensions must match the manifest's metre bounds converted to centimetres. The only permitted conventions are XYZ or YXZ, consistently across every mesh; Z must remain height. Each dimension uses an absolute tolerance of 0.1 cm or relative tolerance of 0.00001, whichever is larger. Success prints seven mesh lines followed by `WOODLAND_EXPORT_PASS meshes=7 surfaces=3 axis=YXZ` (or `XYZ`) and exits 0. Failure prints `WOODLAND_EXPORT_REJECT` and exits 1.

The original seven-mesh draft and revised spring meshes each passed with their own import receipts. The axis conversion is YXZ. Never mix an older receipt with regenerated exports. The checker passed 55 regression checks on the first set, including changed file bytes, swapped IDs, mixed axes, wrong units, altered JSON and unchanged source files.

Geometry checks run during the Blender round trip. This separate checker compares the identity of the exported FBXs and the recorded Unreal import observations. Run the packaged game and review the images for shading, camera visibility and scene density. The rendering host creates seven instance groups, disables their gameplay collision and navigation effects and checks the counts on registration. Ground cover has distance culling. The trees still use one authored detail level.
