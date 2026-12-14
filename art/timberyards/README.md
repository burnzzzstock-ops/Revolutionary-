# The Timber Yard

Blender 4.5.17 LTS builds both phases of the Alder Brook timber yard from the same measurements. The generator creates its own oak, white pine, split cedar, hemp, iron, fieldstone and earth textures. No third-party models or image files are needed. The FBX and editable scene retain export metadata, so keep the original binaries private.

From the repository root, choose an empty folder outside the source tree for the generated kit. On Windows use PowerShell 7 with Blender and Python on the path.

```powershell
$Kit = '../TimberYard'
blender -b --factory-startup --threads 4 --python-exit-code 1 -P art/timberyards/build.py -- --output $Kit
python -B production/Revolutionary/ArtPipeline/TimberYard/check_export.py --meshes $Kit
blender -b --factory-startup --threads 4 --python-exit-code 1 -P art/timberyards/studio.py -- --output $Kit
```

The generator writes TimberYard.blend, four FBXs, the two 2048 × 2048 atlas maps and a manifest. It reimports each FBX and checks geometry bounds, UV range, triangle counts, material and collision object counts. The optional last command renders two studio views on the CPU beside the kit. Their names start with the kit folder name. Blender and FBX metadata can change between runs. Compare the decoded geometry, UVs and textures instead of requiring identical container bytes.

Open the blend file and use Material Preview. The finished yard is visible. Hide it before showing the bare frame or the two lighter meshes at the same pivot. In Edit Mode use the vertex groups to select the pegged oak posts, rafters, crib, log pile, hemp line, bench and other individual sections. UCX objects are hidden wireframes.

The game supplies its own moving planes and benches at the four working positions. A stationary joinery bench behind those positions holds a wooden plane, a mallet and curled shavings. The stock and bench in the shed are scenery. Their appearance does not report the amount held in village stores.

See the [Unreal import instructions](../../production/Revolutionary/ArtPipeline/TimberYard/README.md) for placement and validation.
