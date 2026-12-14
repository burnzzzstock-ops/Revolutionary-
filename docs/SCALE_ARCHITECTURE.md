# Personal band and 5,000-combatant battle architecture

Prepared December 13, 2026 for the Revolutionary project. The initial architecture recommendation is followed by implemented simulation results; `PERFORMANCE.md` records the final measured conditions and limits.

The current design limits the player's personal band to **100 members**, with **5,000 combatants total across all forces** in a larger battle. Companions can become independent generals commanding their own forces outside the player's direct control. The earlier 15,000-soldier requirement is superseded. Existing measurements at that count are historical technical-headroom experiments, not the current product target or a promise of finished-game performance.

## Immediate decision

Build the first runnable mechanics sandbox with the already installed **Godot 4.7.2 standard Windows build and GDScript**. Keep it clearly labeled as a prototype. The inspected machine has an RTX 5090 with approximately 32 GB VRAM, a 16-core/32-thread Ryzen 9, and 61.6 GB usable RAM, but only about 28 GB free on its internal NVMe SSD. Epic Games Launcher is installed; its manifest listed no Unreal Engine installation. Installing a large Unreal toolchain and assets is not the shortest safe path to a runnable result under that storage constraint.

Use `tools/run.ps1` to find the installed Godot executable, or pass its location explicitly with `-Godot`.

The default `%APPDATA%\Godot\export_templates` location produced no installed template directories during this read-only check. A project can run through the installed engine immediately; a standalone Windows export requires a matching export template or another verified export arrangement. Do not call a folder of project files a standalone executable. The installed standard engine is not a verified .NET edition; the presence of the .NET CLI alone does not make C# Godot projects runnable in it.

Subsequently, the official matching Windows templates were downloaded into the workspace, their release SHA-256 was verified, and a native Windows executable was exported and smoke-tested. The repository's README documents reproduction; the local deliverable includes the runtime license notices.

Use generated primitive geometry and a compact continuous terrain in the first playable build. The end-state Unreal direction remains a separate decision once disk space, toolchain, and production requirements are resolved. Do not silently substitute the prototype engine for the intended production engine.

## Prototype layout

Suggested paths inside the requested GitHub repository:

```text
prototype/godot/project.godot
prototype/godot/main.tscn
prototype/godot/scripts/campaign_state.gd
prototype/godot/scripts/economy_sim.gd
prototype/godot/scripts/battle_sim.gd
prototype/godot/scripts/battle_renderer.gd
prototype/godot/scripts/command_controller.gd
prototype/godot/scripts/officer_controller.gd
prototype/godot/scripts/benchmark_runner.gd
prototype/godot/data/starting_regions.json
prototype/godot/data/buildings.json
prototype/godot/data/unit_types.json
prototype/godot/tests/simulation_checks.gd
docs/game-design.md
docs/technical-architecture.md
benchmarks/README.md
```

These are proposed structural divisions rather than the exact current file tree. Keep engine-neutral data and simulation fixtures separate from visuals so another engine can consume the same definitions and test cases. Prefer JSON for portable definitions and versioned fixtures. GDScript scenes, engine APIs, and runtime logic still require implementation work in any other target; a portable data file does not automatically port the game to Spawn or another platform.

The full-map requirement was subsequently locked to **one continuously traversable 3D world across the thirteen colonies**, with a Skyrim-like travel feel, not disconnected tactical regions. The prototype should keep seven starting locations in one coherent coordinate space and let the player move through the intervening terrain. Start with modest procedural terrain and origin-relative coordinates; label geographical compression and placeholder detail honestly. Seven selectable starting entries do not imply seven finished historical settlements.

The first playable loop should include a small village economy, recruitment, one wagon route, two friendly formations, an opposing force, overhead orders, one controllable named officer, musket firing/reloading, pause/slow motion, save/load, and a battle outcome. Streaming distant visual chunks must preserve campaign state and must not become a separate instance-selection system that contradicts the chosen continuous world.

## Authority and data model

Maintain one authoritative simulation state independent of whether anything is rendered. Visual nodes never own the only copy of health, ammunition, ownership, provisions, casualties, or orders. Use stable IDs and versioned save data. An officer is a persistent identity associated with a soldier ID and formation, not a newly spawned person every time the camera changes.

Use packed arrays for battle-scale soldier data: position, heading, allegiance, army ID, command authority, formation ID, health/state, ammunition, reload end time, morale contribution, and deterministic random seed. Sparse dictionaries can hold the richer names, relationships, service records, and family details of important characters. Invest additional detail in the player's band of up to 100 while keeping the larger 5,000-combatant encounter within a measured budget. Do not allocate an expensive autonomous scene-object stack to every background combatant by default.

## Personal band and independent commanders

Treat **allegiance**, **army membership**, and **player command authority** as separate fields. A promoted allied general may remain a Patriot but must no longer be selected, possessed, or redirected by a player command that merely checks `team == 0`. Expose explicit predicates such as whether a unit is directly controllable, whether an officer is eligible for possession, and which army an order addresses.

The personal-band cap applies to living field members, including named companions who are serving in that band. Define explicitly whether a headquarters founder is deployed and consumes a field slot; do not silently create an unlimited extra combatant category. Recruitment must reject an over-cap request atomically before spending population, equipment, or funds. A commander promotion must transfer identity and any assigned troops from the personal roster to an independent force, not clone them.

Keep local military labor accounting separate from personal-party size. Locally recruited soldiers remain absent from city jobs when transferred to an independent general. Promotion must not make them simultaneously available as civilian workers. Preserve wounds, ammunition, equipment, origin, and service history during transfers; count casualties exactly once in the owning army and in the population/economy records.

Independent armies need their own commander ID, roster or conserved strength by recruitment source, provisions, location, objective, and decision state. Their behavior can initially be abstract, provided the interface identifies that limitation. Their soldiers still count toward the combined 5,000-combatant encounter cap. Save/load must preserve who owns each force and prevent a promoted commander from returning as a directly controllable personal companion through stale indexes.

Formations own destination, front direction, spacing, engagement policy, supply reservation, command queue, and formation-level path. Soldiers occupy slots plus bounded local displacement. A formation follows a path through terrain; individuals do local corrections. Neighbor and targeting queries use a spatial grid or formation broad phase. Never compare every soldier with every other soldier every frame.

Suggested initial simulation rates, all to be profiled and tuned: battle state 20 Hz; formation decisions 5–10 Hz; command dispatch 5 Hz or event-driven; city production 1 Hz; economy/campaign travel updated from elapsed simulation time; render interpolation every frame. Use a single explicit simulation clock for pause and slow motion. Store order arrival timestamps in simulation time so paused frames and view changes do not circumvent delayed orders.

## Rendering large armies

Use several spatially bounded MultiMesh groups, divided by formation or grid cell, team, mesh variant, and level of detail. Godot documents that a MultiMesh batches repeated geometry efficiently, but its instances are culled as a group rather than individually. Keeping one giant map-wide MultiMesh would defeat useful culling. See [Godot 4.7 MultiMesh optimization](https://docs.godotengine.org/en/4.7/tutorials/performance/using_multimesh.html).

Initially use simple soldier silhouettes with readable team colors and small per-instance variation. A rendering stress scene can begin with primitive meshes, but its results must be labeled as primitive-mesh results. Replace those with representative meshes, animation, smoke, terrain, and shadows before claiming production-scale performance.

Maintain a mapping between persistent soldier IDs and dense instance slots. Death or culling can swap the last active slot into a removed slot while updating that mapping. Use buffers or update only dirty transforms when useful; benchmark before implementing complex packing. `MultiMesh.buffer`, `custom_aabb`, and `visible_instance_count` are documented in the [Godot 4.7 class reference](https://docs.godotengine.org/en/4.7/classes/class_multimesh.html). A custom AABB must include the current animation and movement extent or soldiers can disappear incorrectly.

Only the controlled officer and a limited nearby subset need full collision bodies, skeletal presentation, and detailed interaction. Promote and demote visual representations without changing authoritative identity, ammunition, health, reload progress, morale, or orders. A soldier who is distant is still a real target in the simulation. Offscreen formations must not gain invulnerability or unlimited supplies.

Shader animation or vertex animation can serve distant infantry later. Detailed locomotion and weapon animation for nearby actors are a separate budget. First-person weapons need their own animation/audio quality pass. Smoke and shadows often become more expensive than basic repeated bodies, so both must appear in the representative benchmark.

## Combat honesty

The current 5,000-combatant limit counts soldiers participating across **all** forces in an encounter, including the player's band, independent allied generals, and enemies. It is not a per-side allowance or merely a campaign roster count. The initial sandbox may use formation-level engagement probabilities for distant volleys and detailed nearby projectile tests, but it must say so explicitly. That approximation is a prototype design choice and does not by itself fulfill the requested maximum realism.

Both views must issue actions to the same battle model. First-person shots consume the controlled officer's real ammunition. Possession cannot reset wounds, replace an eliminated officer, speed reloading, cancel enemy hits, teleport the army, or remove order delays. Nearby and distant combat require consistent casualty accounting even before the full ballistic model exists.

## Parallel work and thread safety

Start with a deterministic single-threaded packed-state simulation. Measure it before adding threads. Coarse independent chunks can later be dispatched to workers, with immutable input snapshots and disjoint output ranges; reduce events in a deterministic order on the main thread. Avoid worker jobs that mutate the active scene tree or share resizable containers unsafely. Godot explicitly documents scene-tree thread restrictions and required synchronization in its [thread-safe APIs guide](https://docs.godotengine.org/en/stable/tutorials/performance/thread_safe_apis.html).

WorkerThreadPool can distribute group tasks but adds overhead, and submitted tasks must be joined for cleanup. Use it for sufficiently large batches, not one tiny job per soldier. See [WorkerThreadPool 4.7](https://docs.godotengine.org/en/4.7/classes/class_workerthreadpool.html). Keep rendering-resource updates on a known safe thread. Do not change the entire renderer threading mode just to claim more CPU utilization.

## Benchmark contract

Implement separate benchmark modes so each result answers a specific question:

| Mode | What runs | What the result establishes |
| --- | --- | --- |
| Simulation only | Fixed-seed formations, orders, engagement, supply, casualties, no viewport | CPU simulation throughput and state correctness; no graphical FPS claim |
| Rendering only | Recorded moving states and camera path, combat simulation disabled | Geometry, animation, shadows, smoke, and instance-update costs |
| Integrated | City production, wagon route, both armies, firing, casualties, commands, camera switching | Actual prototype play performance and spikes |

Once the revised systems are ready for further measurement, use a personal-band workload up to 100 and combined encounter stages of 1,000, 3,000, and 5,000 combatants. Include independent allied commanders in the encounter accounting. Reuse fixed seeds and a recorded camera route. Include an overhead view, an officer viewpoint among the personal band, fast transitions between those views, concentrated volleys, a bridge bottleneck, and a disrupted supply route. Test a worst-case dense scene as well as the typical case. No new benchmark is required while this scope integration is in progress; keep the earlier 15,000-instance artifacts as labeled historical experiments.

Warm up the scene, then measure a fixed interval in a standalone engine run outside the editor. Record engine version, commit SHA, renderer/backend, resolution, quality options, total soldiers, visible instances, detailed actors, CPU simulation p50/p95/p99, frame p50/p95/p99, GPU frame time if available, memory, casualties, and command queue length. Save raw CSV/JSON and a short human summary. Record whether VSync and any scaling are enabled. A headless test result must never be reported as a 1440p graphics benchmark.

The provisional integrated target is 2560 × 1440, 60 FPS, with p95 frame time near or below 16.7 ms and p99 no worse than 25 ms in the representative scene. Those percentile limits describe the proposed acceptance gate, not measurements. Report 1% lows and transition spikes honestly. For a headless 20 Hz simulation, begin with a proposed p95 simulation-step budget of 5 ms so ample time remains for visuals and interaction. Revise budgets based on measured bottlenecks, not by silently reducing the declared soldier count.

## Essential correctness checks

Test meaningful invariants: recruitment consumes people and equipment exactly once and cannot exceed the personal cap; promotion conserves people and removes direct command authority; independent armies retain their local labor cost; goods are conserved across store/loading/in-transit/unloading states; a destroyed convoy cannot deliver its cargo; ammunition never increases by possession; queued orders arrive only after their delay; pause freezes the relevant simulation clock; dead soldiers remain dead through representation changes; save/reload preserves resources, IDs, army membership, command authority, casualty counts, active orders, and clock time. Keep these checks independent from rendering.

## Unreal production path and migration cost

Unreal MassEntity uses data fragments and stateless processors over batches of entities. That is a useful destination for the packed simulation model. The engine's [MassEntity overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-mass-entity-in-unreal-engine) supports the architectural direction, not a promise that this specific game will reach its frame-rate goal with the full 5,000-combatant workload and production assets.

MassGameplay provides representation transitions, spawning, and separate visual/simulation LOD tools. Its documented choices include actor representations and instanced static meshes, with pooling; its documentation also flags limitations in instanced animation. Verify the chosen version before committing to a particular animation path. See [MassGameplay overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-mass-gameplay-in-unreal-engine).

World Partition addresses terrain/world streaming; it does not replace campaign-state persistence, army simulation, or regional logistics. Epic also cautions that using it for a small map that needs no streaming can add overhead. See [World Partition](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine).

Reusable from the Godot sandbox: JSON region/building/unit definitions, design decisions, input semantics, simulation fixtures, measured workload descriptions, original portable art files, and balance findings. Rewritten for Unreal: GDScript, Godot scenes, UI, rendering buffers and shaders, physics integration, navigation, camera/possession code, and engine-specific save plumbing. Do not call this an automatic conversion. A small sandbox limits the rewrite cost; a year of Godot-specific production content would not.

The immediate practical result should be a runnable project, documented controls, passing state checks, and preserved measurement evidence. Production-quality assets, seven authored starting areas, a complete alternate-history campaign, full founder/family and companion progression, independent generals, and a representative 5,000-combatant encounter remain milestones until verified.

## Historical 15,000-soldier experiment

Before the scope changed to a 100-member personal band and 5,000 combined combatants, the battle subsystem, tests, and headless experiment were implemented at `prototype/scripts/battle_sim.gd`, `prototype/tests/test_battle.gd`, and `prototype/tests/benchmark_battle.gd`. Those state tests passed for pause, casualty counting, controlled-officer movement isolation, finite ammunition, reload timing, possession continuity, movement, invalid save rejection, and deterministic continuation after a JSON save round trip. They do not by themselves verify the newer party/promotion requirements.

An actual headless run on the inspected machine began with 15,000 soldiers in 118 formations and measured 300 steps of 0.05 simulation seconds after 60 warmup steps. After correcting opposing army depth to prevent overlapping ranks, setup took 6.610 ms. Step time was p50 2.659 ms, p95 3.496 ms, p99 4.155 ms, and maximum 4.423 ms. The measured loop took 815.688 ms wall time, recorded 4,430 shots, and ended with 7,376 Patriots and 7,058 British soldiers alive. The engine reported roughly 26.2 MB static allocation for this small headless process. These final-layout figures supersede the earlier preliminary run.

This result validates only the historical simplified CPU workload: formation-targeted probabilistic fire on flat terrain with packed arrays. It includes neither rendering nor physics bodies, terrain navigation, animation, smoke, city simulation, full ballistics, or gameplay FPS. Detailed results are preserved in `docs/benchmarks/simulation-15000.json` and explained in `PERFORMANCE.md`. Retain it as technical-headroom evidence; it is neither a product target nor a finished-battle performance claim.

