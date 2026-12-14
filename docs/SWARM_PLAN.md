# Twenty production workstreams

## Integration checkpoint

Use [the current decisions](SLICE_DECISIONS.md) and [test results](VALIDATION.md) before interpreting the historic staging paths below. The production project is tracked under production/Revolutionary. The working reference is Godot 0.6. A staged file is eligible for review only after its private checks pass. Only the coordinator merges into shared sources. These lanes describe responsibilities, independent of how many can run concurrently.

The user requested twenty concurrent workstreams and fast build-play-fix cycles. Three lead threads already own Unreal integration, Blender village assets, and campaign writing/history. The seventeen lanes below have exclusive staging folders. They hand tested artifacts to the coordinator; only the Unreal integration owner edits the production project.

Iteration rule: implement the smallest visible or executable increment first, run the check that matters, report it, then improve it. Avoid prolonged architecture/planning or broad tests before a first artifact exists. Preserve user data and the last working build.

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

