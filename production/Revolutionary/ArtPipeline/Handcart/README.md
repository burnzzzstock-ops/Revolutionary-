# Checked handcart imports

Import the original [Blender handcart](../../../../art/handcart/README.md) into a separate Unreal 5.9 project copy. The three meshes reuse the existing Alder Brook atlas and do not modify other buildings, textures, materials or gameplay.

| Component | Unreal object |
| --- | --- |
| Bed | `/Game/Revolutionary/Kit/Handcart_Bed/SM_Handcart_Bed.SM_Handcart_Bed` |
| Wheel | `/Game/Revolutionary/Kit/Handcart_Wheel/SM_Handcart_Wheel.SM_Handcart_Wheel` |
| Load | `/Game/Revolutionary/Kit/Handcart_Load/SM_Handcart_Load.SM_Handcart_Load` |

All use `/Game/Revolutionary/Kit/Atlas/M_RV_AlderBrook.M_RV_AlderBrook`. The importer checks and reproduces the completed dwelling's recorded unit conversion, forced X-forward orientation, uniform scale 1 and zero import translation and rotation. Blender metres become Unreal centimetres through `100 × (−Y,−X,Z)`.

## Reproduce

Use a fresh separate copy containing the descriptor, Config, existing Content and matching 5.9 editor binaries. Exclude live saves and caches. Keep the three source FBXs, manifest, textures and passing Blender validation report together. From the production project directory in PowerShell 7, set paths for your machine and run the following commands.

```powershell
$importOptions = @{
    EngineRoot = $env:UE_ROOT
    ProjectDir = $ProjectCopy
    MeshRoot = $HandcartAssets
    KitManifest = $OriginalKitManifest
    EvidenceRoot = $ScratchEvidence
    CacheRoot = $ScratchCache
    LockPath = $SharedGpuLock
}
./ArtPipeline/Handcart/Stage-Handcart.ps1 @importOptions -Action Import
./ArtPipeline/Handcart/Stage-Handcart.ps1 @importOptions -Action Verify
python -B ArtPipeline/Handcart/check_export.py --assets $HandcartAssets --pipeline ArtPipeline --kit-manifest $OriginalKitManifest --receipt $VerifyReceipt --content "$ProjectCopy/Content"
```

The wrapper checks source bytes before launching, takes the shared GPU lease and runs a hidden offscreen D3D11 editor. Temp, Zen and LocalDDC are process-local paths under the supplied cache root. Environment variables are restored afterward. It requires a successful exit, explicit log marker and validated receipt. The default authoring project is this script's production project, with an optional `-AuthoringProject` override for a relocated tool bundle.

Import refuses occupied destination folders and saves only the three new mesh packages after all in-memory checks pass. Verify starts another editor process, reloads the saved packages and writes no Content. Both record the exact engine version, source and package hashes, mesh identities, triangle counts, bounds, atlas material, UV/LOD/collision counts and existing Content hashes. Imports may add only the three expected packages. Editor work is not transactional, so use a new copy after an interrupted import rather than overwriting assets.

## Stage verified packages

```powershell
python -B ArtPipeline/Handcart/stage_verified.py --assets $HandcartAssets --kit-manifest $OriginalKitManifest --receipt $VerifyReceipt --from-content "$ProjectCopy/Content" --to-content Content --evidence $FreshStagingReceipt
```

Staging requires the separate-process Verify receipt, checks the copied package hashes and requires the receiving checkout to match every protected file in the verified copy. It refuses occupied destinations, writes only the three new `.uasset` files and verifies that all previous Content stayed byte-identical. Keep evidence outside the checkout. Never copy the whole Content tree back.

## Runtime contract

Use positive unit scale. The bed and load have ground origins directly below the axle. Place the two wheel instances at `(0,−56.3,39.5)` and `(0,56.3,39.5)` cm. The wheel pivot is axle-centred, its axle is local Y and its radius is 39.5 cm. Bed and cargo remain fixed relative to the cart while wheels rotate. Remove the cargo only when the authoritative delivery completes. Preserve route timing and inventory semantics.

All three meshes have one LOD, one UV channel, one atlas material and no collision. Counts are Bed 2,140 triangles, Wheel 3,012 and Load 1,276. Source and Unreal bounds must agree within 0.01 cm. Nominal crew-to-axle clearance is narrow and requires a moving engine review. The checked import does not establish rendered quality, character contact, collision or runtime integration.
