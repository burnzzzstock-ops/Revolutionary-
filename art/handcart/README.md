# Original two-wheel handcart

This editable Blender kit replaces the decorative cart drawn in `HomesteadScene.cpp`. It supplies a wooden bed, separately pivoted spoked wheel and removable timber load. The fifteen visible timbers represent the delivery visually and do not change its inventory accounting. All geometry is original project work using the existing `art/src` procedural helpers and unchanged Alder Brook atlas.

The planked bed has paired runners, rounded grips, stakes, pegs and iron fittings. Each wheel has six wooden felloes, twelve spokes, an iron tyre and a turned hub. Load spacers support the timber tiers, with modeled rope bindings. One atlas material and UV0 serve all three meshes. There are no collision meshes, animation tracks or third-party art.

## Reproduce with Blender

From the repository root, set `$Blender` to Blender 4.5.17, `$OriginalKit` to the generated original kit containing its manifest and Textures directory, and `$HandcartAssets` to a fresh output folder outside the checkout. Use one CPU thread and ensure sufficient physical and commit memory before launching. These commands do not render.

```powershell
& $Blender --background --factory-startup --threads 1 --python-exit-code 2 --python art/handcart/generate.py -- --source art/src --kit $OriginalKit --output $HandcartAssets
& $Blender --background --factory-startup --threads 1 --python-exit-code 2 --python art/handcart/validate.py -- --source art/src --assets $HandcartAssets
python -B production/Revolutionary/ArtPipeline/Handcart/check_export.py --assets $HandcartAssets --pipeline production/Revolutionary/ArtPipeline --kit-manifest "$OriginalKit/manifest.json"
```

Outputs include `Handcart.blend`, `SM_RV_Handcart_Bed.fbx`, `SM_RV_Handcart_Wheel.fbx`, `SM_RV_Handcart_Load.fbx`, the copied atlas, `manifest.json` and `validation.json`. The blend contains the assembled cart with two linked wheel instances and packed, relatively named atlas textures. Each FBX exports one mesh at its independent origin. Keep generated binaries outside source control.

Validation reimports every FBX and checks finite, outward, closed geometry, triangle counts, UV gutters, metre bounds, pivots and hashes. It tests wheel radius and axle orientation, 65 analytic rotation samples for ground clearance, load contact height and packed textures. Blender 4.5.17 passed these checks for Bed with 2,140 triangles, Wheel with 3,012 and Load with 1,276. The assembly with two wheels totals 9,440 triangles.

## Assembly contract

| Mesh | Local runtime placement in metres |
| --- | --- |
| Bed | Origin at ground below the axle, `(0,0,0)` |
| Wheel | Axle-centred pivot, instantiate at `(0,−0.563,0.395)` and `(0,0.563,0.395)` |
| Load | Same origin as bed, attach at `(0,0,0)` and remove only on actual delivery |

Runtime +X is forward, +Y is the axle and +Z is up. Wheel radius is 0.395 m. Rotate around local Y using the existing `−distance / 0.395` radians and confirm the sign in the moving engine view. Both wheels use the same symmetric mesh with positive unit scale. Bed and load never rotate with the wheels. Preserve the existing authoritative route clock and cargo transfer.

Blender uses −Y forward and +Z up. The existing standard Unreal FBX settings convert metres to centimetres as `100 × (−Y,−X,Z)`. Do not recenter meshes or compensate with actor scale. The wheel axle is Blender X and runtime Y.

Four supporting contact anchors are at x ±0.55, y ±0.306, z 0.568 m. Grips are at `(1.28,±0.395,0.49)` m, matching the current drawing. The narrowest nominal lateral gap between a 0.23 m crew radius at y ±0.91 m and the axle tip is 0.006 m. This is a geometric measurement, not a collision or hand-animation acceptance test. Moving crew clearance, hand poses and wheel direction require runtime visual review.

The [checked Unreal pipeline](../../production/Revolutionary/ArtPipeline/Handcart/README.md) imports into a separate project, reloads assets in a fresh process and stages only the three verified packages. A future asset bundle must include these scripts and their original `art/src` dependencies as well as the generated files.

## Verified Unreal handoff

Unreal 5.9.0 build 61469031 imported all three meshes in an isolated project. A second editor process reloaded and verified the saved packages. Each retained its exact triangle count, one UV channel, one atlas material slot and no collision. Maximum source-to-engine bounds error was 0.00000763 cm. Import and staging preserved all 43 pre-existing Content files byte for byte. Fresh-process verification preserved all 46 files. Only the following three packages were added to the authoring checkout's ignored Content directory.

| Package under `Revolutionary/Kit` | SHA-256 |
| --- | --- |
| `Handcart_Bed/SM_Handcart_Bed.uasset` | `ce69ce5afa6b5ffc37e10422d62312e08349aa0942d6448caacf8259911fb0c8` |
| `Handcart_Wheel/SM_Handcart_Wheel.uasset` | `852a726eb8aedef3a05daab4bca055d78d16881402c85f4b0e0dc9acc326fa2b` |
| `Handcart_Load/SM_Handcart_Load.uasset` | `e22a35a252b778cb179bed159464105a4f42fc48442a7e97d3987cd0252311f7` |

The offline checker passed against the staged packages. Fifteen altered receipt controls were rejected, including changed identity, geometry counts, material, UVs, collision, bounds, nonfinite coordinates, wheel assembly, actor scale, package path, source hash and protected-content flag. The local handoff retains separate import, verify and staging receipts. This establishes the asset import and packaging contract. Moving crew clearance, runtime wheel direction and rendered appearance remain separate checks.
