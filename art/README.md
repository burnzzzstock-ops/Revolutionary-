# Alder Brook — portable Blender source kit

Generate the Revolutionary project's original village meshes and texture atlas locally. This small source bundle contains no models, images, executables, accounts or machine-specific paths. It needs Blender 4.5 LTS, its bundled NumPy, and Python 3.10+ to run the optional launcher. No packages, network connection, downloads or cloud credentials are required by the generator.

## Build

From this folder, with Blender on PATH:

```sh
python build_assets.py --blender blender --threads 4 --village
```

Alternatively supply `--blender` with the path to your Blender executable. The launcher resolves its scripts relative to itself, creates an isolated Blender user directory under the output, and requires an empty destination. Use `--output another-folder` to select a fresh destination. It never deletes an existing kit. Omit `--village` to skip the larger composed village scene. All launcher stages are CPU-only and **do not render**.

With no separate Python installation, run these Blender commands in order:

```sh
blender --background --factory-startup --threads 4 --python-exit-code 2 --python src/build.py -- build/AlderBrook
blender --background --factory-startup --threads 4 --python-exit-code 2 --python src/verify_fbx.py -- build/AlderBrook
blender --background --factory-startup --threads 4 --python-exit-code 2 --python src/verify_contract.py -- build/AlderBrook
blender --background --factory-startup --threads 4 --python-exit-code 2 --python src/village.py -- build/AlderBrook --no-render
```

The direct Blender commands use Blender's normal user resource locations; the launcher isolates these automatically. `build.py` creates its destination folders. `village.py` consumes the built FBXs and atlas, so it must follow the asset build.

## Generated contract

- `AlderBrook_Library.blend`: editable part collections, paired LODs and packed textures.
- `AlderBrook_Village.blend`: optional staged hamlet, terrain, foliage, lights and cameras.
- `FBX/SM_RV_<Asset>.fbx`: 13 LOD0 variants with `UCX_SM_RV_<Asset>_<index>` convex collision objects.
- `LOD1/SM_RV_<Asset>_LOD1.fbx`: corresponding reduced meshes, no collision objects.
- `Textures/T_RV_AlderBrook_BC.png`: 4096×4096 RGB base color.
- `Textures/T_RV_AlderBrook_N_GL.png`: 4096×4096 RGB tangent normal, OpenGL convention.
- `Textures/T_RV_AlderBrook_ORM.png`: 4096×4096 RGB; red occlusion, green roughness, blue metalness. The occlusion channel is currently uniformly unoccluded, not a baked cavity map.
- `manifest.json`: schema `revolutionary.alderbrook.1`, metre scale, +Z up, −Y front, asset dimensions, pivot rules, sockets, triangle counts, collision names and per-file SHA-256 checksums.
- `validation.json` and `contract-validation.json`: actual generated-file checks, not copied assurances.

The variants are TimberDwelling, EnglishBarn, VillageSmithy, TimberBridge, SplitRail, FenceEnd, FieldGate, FieldstoneWall, SupplyWagon, SupplyWagonEmpty, Barrel, Crate and GrainSack. The gate is a static closed assembly. These are exterior/environment assets; interiors, articulated rigs, animations, gameplay colliders and interaction scripts require engine work.

`src/verify_fbx.py` reimports every FBX into fresh Blender scenes. It verifies object naming, manifest checksums, triangle counts, metre-scale bounds and pivots, closed outward mesh shells, UV coverage and gutters, material assignment and convex collision solids. `src/verify_contract.py` checks all 29 FBX/texture checksums, PNG dimensions/format and the Godot converter's 11 required variants.

## Godot 0.3 integration

The project's existing `prototype/assets/convert_alderbrook.py` takes the generated kit directory as its argument after `--`, running in Blender background mode. It verifies the new kit's manifest hashes, imports 11 LOD0 variants, strips the FBX collision objects and materials, then writes `Village.glb`, BC/N_GL/ORM images and new source hashes beside that converter. TimberBridge and FieldGate are deliberately excluded by that converter. It imports the library assets, not the composed village scene.

Generate the kit, then invoke the converter from your own checkout with its actual relative location. Do not substitute stale `source_hashes.json` from another generated FBX batch: the converter refreshes that evidence. This source bundle preserves the expected names and material atlas layout; it does not modify the game project or run Godot automatically.

## Unreal integration

The FBXs carry metre-aware transforms, a single `M_RV_AlderBrook` material slot, UV0 and named convex collision objects. Import a single LOD0 asset with its matching collision meshes, then its corresponding LOD1. Epic documents the `UCX_` naming convention in its [FBX static mesh pipeline](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-static-mesh-pipeline-in-unreal-engine). Reconstruct the material using the BC, normal and ORM channels above. The normal map is OpenGL convention; adjust its green channel or import convention for your Unreal material pipeline. The [Texture Asset Editor](https://dev.epicgames.com/documentation/unreal-engine/texture-asset-editor-in-unreal-engine) includes a Flip Green Channel setting. Confirm dimensions and collision behavior in the target project before deployment. Unreal itself was not exercised by this source-bundle validation, and importer configuration is not guaranteed by a Blender round trip.

## Reproducibility and provenance

The procedural mesh builders, atlas, tree geometry and scene composition were authored for this project. No third-party meshes, photographs, scanned surfaces, generated-image services or external fonts are embedded. The original source comments retain historical-context links; the designs are fictional interpretations, not certified reconstructions of specific buildings or vehicles. The renderer uses Blender's bundled Bfont when an optional inventory plate is requested.

Named random generators use fixed seeds, making geometry/layout and texture generation repeatable with the tested Blender/NumPy versions. Blender .blend and FBX metadata can vary between runs or versions, so binary byte identity is **not** promised. Each run records hashes for its own generated files. See `VALIDATION.md` for the smoke-build results and `source-provenance.json` for original/copied script hashes and the small portability changes.

No new license is assigned by this bundle. Apply the containing repository's license and the project owner's permissions; historical-reference websites and Blender remain governed by their respective terms.

Optional rendering is explicit and separate: `src/catalog.py` renders an inventory plate, while `src/village.py` renders a chosen camera unless `--no-render` is supplied. The launcher always supplies `--no-render` and never invokes the catalog renderer. No renders or binary Blender distribution are included in the source archive.
