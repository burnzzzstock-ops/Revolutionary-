# Twenty production workstreams

## Integration checkpoint

Use [the current decisions](SLICE_DECISIONS.md) and [test results](VALIDATION.md) before interpreting the historic staging paths below. The production project is tracked under production/Revolutionary. The working reference is Godot 0.6. A staged file is eligible for review only after its private checks pass. Only the coordinator merges into shared sources. These lanes describe responsibilities, independent of how many can run concurrently.

## Unreal 0.9 handoff

The coordinator and up to three specialists shared the work. One person owned each change at a time. Packaged GPU tests ran in sequence. Gemini 4 Neon High provided two separate image reviews for this milestone.

| Owner | Integrated work | Evidence |
| --- | --- | --- |
| Unreal integration | Household choices, village output, camera controls, image loading, materials, Windows packaging | Five editor tests and [packaged checks](VALIDATION.md) |
| Independent commands | Living members on the road, commander changes, patrol poses and the release input audit | AlliedPatrolTests and the full kit preflight |
| Household and testing | Family book controls, paired fare scenarios and player instructions | FamilyBook, HouseholdTests and [play guide](../production/Revolutionary/PLAY-WINDOWS.md) |
| Blender and motion | Seated driver, color transfer and editable art handoff | FBX round trip, [Unreal import](../production/Revolutionary/ArtPipeline/Teamster/README.md) and the four wagon views |
| Neon review | Read the fare and crew values, examine the driver on the road | [Jobs 14 and 15](NEON_REPORT.md) |

For the next iteration, assign the named absence and return to one simulation owner. A second owner stages a clearer way to identify the independent group among villagers. A third checks reins, turnout and wheel contact on the existing route. The coordinator joins the changes, runs both household paths and compares the [camera measurements](PERFORMANCE.md). Preserve the last working build.

## Historical staging assignments

The original plan split the work between three leads for Unreal integration, Blender village assets and campaign writing, plus the following seventeen specialties.

| Lane | Ownership |
| --- | --- |
| Unreal production | work/unreal-production |
| Blender village art | work/asset-production |
| Characters and historical writing | work/campaign-content |
| Economy and workforce | work/lanes/economy |
| Wagons and supply | work/lanes/logistics |
| Company and commissions | work/lanes/company |
| Muskets and ballistics | work/lanes/firearms |
| Formation command AI | work/lanes/formations |
| Autonomous generals | work/lanes/generals |
| Campaign saves | work/lanes/persistence |
| Terrain and crossings | work/lanes/terrain |
| Game interface | work/lanes/interface |
| Blender character foundation | work/lanes/characters |
| Blender muskets and equipment | work/lanes/weapons_art |
| Battle and village audio | work/lanes/audio |
| Musket smoke and feedback | work/lanes/effects |
| Navigation and cover | work/lanes/navigation |
| Battle profiling harness | work/lanes/performance |
| Independent gameplay QA | work/lanes/qa |
| Windows builds and packaging | work/lanes/release |

Each lane owns its HANDOFF.md, code/assets and focused checks. Read the latest coordination and goal files. Small shared API requests belong in each handoff; do not race to edit shared schemas. The current Godot prototype remains playable while Unreal is established. Spawn has a separate existing owner and must not be overwritten. Only one heavyweight GPU workload at a time. Use available capacity; a request for thought power is not a literal numerical token or spending allowance.

