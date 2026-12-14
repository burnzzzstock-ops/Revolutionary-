# Reproducibility smoke build

Tested with Blender **4.5.17 LTS** and its bundled Python/NumPy, on 2026-12-14 UTC. The recipe used background mode, factory startup, four CPU threads and no rendering. No GPU render workload was started.

Results:

- All 13 asset variants generated, each with LOD0 and reduced LOD1: **26 FBX files**.
- All 26 FBXs passed independent Blender reimport, topology, UV, naming, bounds, origin, material, collision-convexity and checksum checks.
- Three **4096×4096, 8-bit RGB PNGs** generated from seeded procedural functions.
- All **29 manifest file checksums** matched the generated FBXs/textures.
- The **11-variant Godot 0.3 input contract** passed. Bridge and gate remain available in the kit but are excluded by that game converter.
- Editable compressed library .blend saved: **62,001,068 bytes**.
- Optional populated compressed village .blend saved without rendering: **709,620,922 bytes**.

Those binaries are private smoke-build products and are deliberately excluded from the source archive. The village scene is substantially larger than the library and uses detailed scenery; it is not the runtime game level. `evidence/` contains the generated validation reports with relative asset paths only.

The initial run's default Blender extension-cache location was unwritable under the restricted test environment; Blender continued successfully without that cache. The final portable launcher redirects all Blender user-resource directories into its output folder, using environment options supported by Blender 4.5. This portability adjustment does not alter geometry or textures.

What this proves: the checked-in scripts independently generate the assets and validation data required by the existing converter. What it does not prove: Unreal importer compatibility in a running Unreal project, Godot import/runtime performance, visual equivalence across Blender versions, cross-platform byte-identical .blend/FBX files, or AAA production readiness. No engine importer or renderer was run for this bundle.
