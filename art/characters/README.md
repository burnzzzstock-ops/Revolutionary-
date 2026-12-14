# Alder Brook characters and draft team

Original procedural sources for Blender 4.5.17 LTS. Run from this folder with Blender and Python on your path. Use a fresh destination for each character kit.

```powershell
blender -b --factory-startup --python-exit-code 1 -P build.py -- export --out ./build
blender -b --factory-startup --python-exit-code 1 -P verify.py -- ./build
python -B ../../production/Revolutionary/ArtPipeline/Characters/rig_contract.py ./build
```

Open `AlderBrook_Militia.blend` and switch visibility between the ten meshes on the shared armature. The officer wears a long coat, the militiaman a shorter jacket, and the civilian a dyed waistcoat over linen with rolled sleeves and a tied apron. The five characters share one adult frame. Their jaws, brows, noses, hair, clothing and finger poses vary by role. They are fictional designs. The general civilian, Enoch Pike and Reuben Fiske wear the same work outfit. Their hands use fixed grips. There are no finger or facial animation bones.

The generator exports five self-contained GLBs, ten FBX meshes, separate animation FBXs and two packed texture maps. The [Unreal importer](../../production/Revolutionary/ArtPipeline/Characters/README.md) uses the idle and walk loops. The generator validates geometry, weights, UVs and loop contact. The second command reads all eighteen exports back into Blender, compares FBX rest matrices and non-head civilian geometry, checks the editable scene and creates validation.json. Compare generated geometry and loop streams when repeating a build. Blender records metadata in FBX and blend files that can vary between runs.

## The Pike household

Enoch Pike has a broad jaw, a long nose, heavy brows and grey temples leading to a tied nape. Reuben Fiske has a narrower chin, a short nose, freckles and a low fringe. Their sculpted details use the existing 4 × 4 atlas. Both silhouettes carry into the lower detail level. Hands, clothing, body proportions and their bone weights match the original civilian so that the work motions can be reused.

For paired CPU portraits, use a separate output directory.

```powershell
blender -b --factory-startup -t 4 --python-exit-code 1 -P build.py -- neighbors --out ./neighbors
```

Compare Household.png, Profiles.png and HouseholdLOD1.png. The reduced mesh is intentionally shown at close range for inspection. Use full detail in portraits.

For an optional CPU wardrobe check, run `blender -b --factory-startup --python-exit-code 1 -P build.py -- portrait --out ./review` separately. Studio objects belong only in the review scene.

## Earlier Godot prototype

The prototype already contains playable exports. To deliberately update that separate version, run `blender -b --factory-startup --python-exit-code 1 -P horse.py -- ./build` and `python share_atlas.py`. The latter writes slim GLBs and shared maps into `prototype/assets/characters`. Copy `build/DraftHorse.glb` there when updating the horse and reimport the prototype. Its horse uses vertex colors and the saved route phase.
