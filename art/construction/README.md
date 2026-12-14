# A House on the Brook · construction art

Two original intermediate stages for the existing dwelling. Unreal 0.11 uses the foundation at 30 seconds and the frame at 45 seconds. See [import and verification](../../production/Revolutionary/ArtPipeline/Homestead/README.md). The original 0.10 study records the assets before integration. Collision and access checks use gameplay bounds.

`SM_RV_TimberDwelling_Foundation` preserves the original irregular stone courses and front steps. Its open underfloor exposes support beams, bridged joists and partially laid boards. Seasoned boards are stacked on spacers beside a small supply of pegs and straps.

`SM_RV_TimberDwelling_Frame` adds connected timber bents, knee braces, door and window openings, tied rafters, collars, purlins and a ridge. Projecting tenons, bearing shoulders, wooden pegs and forged straps give close views detail. These are intersecting closed art solids, not a structural engineering model or a joinery simulation.

## Scale and material

Both FBXs share the finished house's origin at the wall-footprint centre at grade: Blender metres, +Z up, −Y entrance. Wall footprint is 7.8 × 5.6 m; entrance anchor is `(0, -2.8, 0.436)` m. Intermediate geometry stays inside the finished house's overall envelope. Both stages export at the origin with identity object transforms, using the existing kit's `global_scale=1`, `apply_unit_scale=True`, `FBX_SCALE_NONE`, −Y forward / Z up convention. Confirm centimetre conversion and orientation in the target importer before integration.

Each FBX contains one static mesh, one `M_RV_AlderBrook` material, UV0 and no collision. The unchanged original 4096² BC / OpenGL normal / ORM atlas is copied and hashed. UV triangles stay inside padded atlas cells. The normal green-channel convention must match the eventual engine material. No generated collision should be assumed appropriate for a partly built house.

`HomesteadConstruction.blend` contains separate **Foundation** and **Frame** scenes, each with named editable mesh groups at the same origin, packed atlas images, a preview camera and two area lights. Preview cameras/lights do not enter the FBXs. No render runs during generation or verification.

## Reproduce and validate

Use Blender 4.5 LTS and the complete existing `art/src` directory beside `art/construction`. The kit must contain its original `manifest.json` and `Textures` directory. Supply an empty destination outside the repository. From the repository root:

```powershell
blender --background --factory-startup --threads 2 --python-exit-code 2 --python art/construction/generate.py -- --kit <existing-AlderBrook-kit> --output <new-construction-folder>
blender --background --factory-startup --threads 2 --python-exit-code 2 --python art/construction/validate.py -- --kit <existing-AlderBrook-kit> --output <new-construction-folder>
```

Run each in a separate process. For unattended Windows launches, use `Start-Process -WindowStyle Hidden -Wait` with stdout/stderr directed into a separate scratch directory. Set Blender's user configuration and resource locations to scratch folders if complete isolation is required. The generator refuses a nonempty destination and does not modify the source kit.

Validation reimports the actual FBXs into fresh scenes and checks names, file hashes, world bounds, grade-centred pivots, triangle counts, finite coordinates, nondegenerate triangles, closed outward shells, one material, noncollapsed UVs and atlas gutters. Bounds are compared both with the generated manifest and the original house's envelope. `validation.json` records the measured results. These checks cover the Blender round trip. Unreal import remains to be tested.

In Blender 4.5.17 the foundation passed with 11,380 triangles and the frame with 17,376. Reimport changed bounds by less than 0.000001 m. Both fit within the completed house's envelope. The validator also reopens the editable blend and checks its two scenes, part origins, CPU preview setup and packed atlas images. We compared the stages with the finished house in a Blender render. They have not yet appeared in the packaged game.

## Compare the three stages

The original [Blender study](../homestead_study.py) reads both FBXs and the finished house from the village kit, then uses the common color, normal and packed material maps. It renders an orthographic 3840 × 2160 study on the CPU. For a quick proof, append 1440 as a fourth argument after the PNG filename. Use a new output filename each time.

~~~powershell
blender --background --factory-startup --threads 3 --python-exit-code 2 --python art/homestead_study.py -- <existing-AlderBrook-kit> <new-construction-folder> <new-output.png>
~~~

## Individual CPU views and bundling

A single-frame CPU preview can use the prepared scene without changing the source asset:

```powershell
blender --background <new-construction-folder>/HomesteadConstruction.blend --threads 2 --scene Frame --engine CYCLES --render-output <separate-preview-folder>/frame- --render-frame 1
blender --background <new-construction-folder>/HomesteadConstruction.blend --threads 2 --scene Foundation --engine CYCLES --render-output <separate-preview-folder>/foundation- --render-frame 1
```

The saved scenes specify Cycles CPU, two threads, 24 samples, and 1600 × 1100 pixels. Preview rendering is optional and was not used to validate geometry. For a source bundle include this directory, its sibling `art/src` dependencies, both FBXs, the editable blend, `manifest.json`, `validation.json` and `Textures`. Preserve the directory layout and run validation again after extraction. Do not replace the completed house or current release assets with these intermediates.

All additions and the reused atlas are original procedural work for this project. No third-party meshes, scans, photographs or image-generation services are used. Seeds and geometry are deterministic; Blender/FBX timestamps may make binary hashes differ on regeneration. Each run records its own hashes.
