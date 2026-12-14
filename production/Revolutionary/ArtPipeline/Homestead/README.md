# Homestead construction imports

Import the original foundation and raised frame from `art/construction` into a separate Unreal 5.9 project copy. The two meshes reuse the completed dwelling's existing atlas and do not create or modify materials, textures, other buildings or gameplay.

| Stage | Unreal object |
| --- | --- |
| Foundation | `/Game/Revolutionary/Kit/TimberDwelling_Foundation/SM_TimberDwelling_Foundation.SM_TimberDwelling_Foundation` |
| Frame | `/Game/Revolutionary/Kit/TimberDwelling_Frame/SM_TimberDwelling_Frame.SM_TimberDwelling_Frame` |

Both use `/Game/Revolutionary/Kit/Atlas/M_RV_AlderBrook.M_RV_AlderBrook`. The finished house is `/Game/Revolutionary/Kit/TimberDwelling/SM_TimberDwelling.SM_TimberDwelling`.

## Reproduce

Use a fresh project copy with its existing Content, Config, descriptor and matching 5.9 editor binaries. Do not include live saves or caches. Keep source meshes, their manifest, textures and passing Blender validation report together. The original kit manifest supplies the final house envelope and atlas hashes. From the production project directory in PowerShell 7, set the paths for your machine and run the following commands.

```powershell
$importOptions = @{
    EngineRoot = $env:UE_ROOT
    ProjectDir = $ProjectCopy
    MeshRoot = $ConstructionAssets
    KitManifest = $OriginalKitManifest
    EvidenceRoot = $ScratchEvidence
    CacheRoot = $ScratchCache
    LockPath = $SharedGpuLock
}
./ArtPipeline/Homestead/Stage-Homestead.ps1 @importOptions -Action Import
./ArtPipeline/Homestead/Stage-Homestead.ps1 @importOptions -Action Verify
```

The wrapper runs the offline checks, takes the shared GPU lease, launches a hidden offscreen D3D11 editor, requires the success marker and receipt, and checks the saved packages. It restores process environment variables afterward. `Temp`, `Zen` and `LocalDDC` are subdirectories of the supplied cache root. There are no machine-specific paths in the pipeline. Imports refuse occupied destination folders. Verification opens the existing assets in a fresh editor process without saving them. Editor work is not transactional, so use a new separate copy after an interrupted import instead of overwriting assets.

```powershell
python -B ArtPipeline/Homestead/check.py --meshes $ConstructionAssets --kit-manifest $OriginalKitManifest --receipt $VerifyReceipt --content "$ProjectCopy/Content"
```

## Transform and acceptance

The importer checks the original dwelling's recorded import settings and reproduces its uniform scale 1, zero translation and zero rotation, scene-unit conversion and forced X-forward transform. Blender metres become Unreal centimetres through `100 × (−Y, −X, Z)`. Do not recenter these meshes. Their origin is the wall footprint centre at grade. Keep the same actor location, rotation and unit scale when replacing one stage with the next or with the completed house. The source entrance anchor `(0, −2.8, 0.436)` m becomes local Unreal `(280, 0, 43.6)` cm before the actor rotation. The existing runtime house uses yaw +90 or −90 according to its plot.

Each stage has one LOD, one atlas material slot, UV0 and no imported or generated collision. Foundation has 11,380 triangles and Frame has 17,376. The importer checks source FBX bytes, UVs, triangle counts, bounds, the original atlas hashes and the passing Blender report. Unreal bounds must match the signed axis conversion within 0.1 cm. The completed house is independently checked against the original kit manifest.

Receipts record the source hashes, exact objects, measured bounds, import transform, material, UV/LOD/collision counts, saved package hashes and hashes of every existing Content file. Import may add only the two mesh packages, and verification may change no Content file. Copy only those two new `.uasset` files into the authoring checkout after the separate-process verification succeeds, refusing existing targets and comparing copied hashes. Never copy the whole Content directory back.

The staging helper checks that the receiving checkout still matches every existing package in the verified copy, refuses occupied destinations and writes only the two new meshes. Its evidence belongs outside the source checkout.

```powershell
python -B ArtPipeline/Homestead/stage_verified.py --meshes $ConstructionAssets --kit-manifest $OriginalKitManifest --receipt $VerifyReceipt --from-content "$ProjectCopy/Content" --to-content Content --evidence $FreshStagingReceipt
```

This is an art import contract. It does not implement construction timing, deliveries, placement rules, navigation, terrain integration or collision. Runtime components should retain the existing decorative mesh policy until those systems provide their own tested behavior. A successful import is not a rendered visual acceptance test.

## Verified 0.11 import

Unreal 5.9.0 build 61469031 imported both meshes and a second editor process reloaded and checked the saved packages. Both retained their exact triangle counts, one UV channel, one atlas material and no collision. The bounds matched the source axis conversion within 0.0001 cm. All 41 pre-existing Content files remained byte-identical during import and staging. Verification preserved all 43 files. Only the following two packages were staged into the ignored authoring Content directory.

| Package | SHA-256 |
| --- | --- |
| `TimberDwelling_Foundation/SM_TimberDwelling_Foundation.uasset` | `96ec086c7754743b842f70596e54fb02f8b30dd17a17f6bbb3fad622e4ec3af5` |
| `TimberDwelling_Frame/SM_TimberDwelling_Frame.uasset` | `8bf6c862ac616f6add4701a467344119859041fb138ee12d4256fccfa3312361` |

The local handoff includes separate import, verify and staging receipts. The release tool's required Content entries match these exact package paths. Runtime placement and rendered review remain separate from this import result.
