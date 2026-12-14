# Staging the timber yard

Build the [original Blender kit](../../../../art/timberyards/README.md) first. Use a separate UE 5.9 project copy with the editor target built and the editor Python plugin enabled. Run from the project directory with PowerShell 7. Set the three environment variables below to the kit folder, engine root and shared lock path. The import requires an empty destination.

```powershell
$stage = './ArtPipeline/TimberYard/Stage-TimberYard.ps1'
$settings = @{ MeshRoot = $env:RV_YARD_KIT; EngineRoot = $env:UE_ROOT; LockPath = $env:REV_GPU_LOCK }
& $stage @settings -Action Import
& $stage @settings -Action Verify
```

Each command starts its own offscreen editor under the GPU lease and leaves a unique JSON receipt in Saved/TimberYard. Verify reads the stored objects and checks their hashes, bounds, UV channels, LOD geometry, assigned material and UCX count. To check source data without the editor use `python -B ArtPipeline/TimberYard/check_export.py --meshes $env:RV_YARD_KIT`. Add `--receipt <file>` to compare the measured import with that exact source kit.

The five assets live in /Game/Revolutionary/TimberYard. Both meshes use one M_RV_TimberYard slot. Base color is sRGB. The linear ORM map stores occlusion in red, roughness in green and metallic in blue. UV0 deliberately reuses texture space across similar members, with the grain following each piece. It is unsuitable as a unique lightmap UV.

| Mesh | Triangles at LOD0 / LOD1 | Convex hulls |
| --- | ---: | ---: |
| SM_RV_YardFrame | 2,180 / 588 | 4 |
| SM_RV_TimberYard | 23,488 / 2,610 | 8 |

Place one phase at the lot center at grade, scale one. Unreal local +Y faces the road. Use yaw zero for negative world Y and 180 degrees for positive world Y. The four stone feet are at all combinations of X ±295 and Y ±108 cm. Their tops are at 16 cm. The canopy extends above the clear working lanes. Ground-level stock, posts and tools stay inside X ±320 and Y ±132 cm. Earth and loose chips extend beyond those bounds.

Keep moving crew props in the runtime. The surface is low relief with no per-chip collision. Hulls approximate the posts and stored materials, excluding the open air above. Gameplay paths and movement checks remain the responsibility of the village simulation. Studio views alone cannot validate game lighting or navigation.
