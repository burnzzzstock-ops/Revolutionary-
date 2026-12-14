# Measured prototype performance

## The Return Fare · 0.4 · 2560 × 1440

Two uncapped, offscreen Windows runs of commit `67c4d5c` recorded 15,844 post-draw intervals over about 50 seconds. Godot 4.7.2 used its OpenGL compatibility renderer, a GeForce RTX 5090 and a Ryzen 9 9950X3D2. The longer run used the following 15-second windows.

| View | Frames | Median | 95th percentile | 99th percentile | Peak working set |
| --- | ---: | ---: | ---: | ---: | ---: |
| Village, loaded wagon | 4,304 | 3.54 ms | 4.84 ms | 5.72 ms | 308 MiB |
| Lieutenant at the crossing | 5,200 | 2.93 ms | 4.18 ms | 4.89 ms | 308 MiB |

The village had eight buildings, 71 civilian workers in the economy and 25 Patriots. The officer measurement began with 25 Patriots and 18 British. The wagon moved during the village window and waited during the defense. One interval across both runs exceeded 16.67 ms, reaching 23.76 ms. The offscreen test cannot establish display pacing, input latency, 0.5 recovery performance, Unreal performance or capacity for a 5,000-person battle. See [source hashes](benchmarks/return-fare-04/manifest.json) and [the second result](benchmarks/return-fare-04/take02.json).

The current product scope is a **personal band of at most 100**, with larger battles capped at **5,000 combatants across all participating forces combined**. Companions can become independent generals whose armies are outside direct player control. The earlier 15,000-soldier runs below are retained only as historical technical-headroom experiments; 15,000 is no longer a product target.

These measurements were collected on the development PC on December 13, 2026, before that scope revision. They establish early simulation and instancing throughput. They do **not** establish the performance of a finished game, full historical ballistics, production characters, or a populated thirteen-colony world. No additional benchmark run was made for the new scope.

The machine reported an NVIDIA GeForce RTX 5090 with approximately 32 GB VRAM, a 16-core/32-thread AMD Ryzen 9 9950X3D2, 61.6 GB usable RAM, and Windows 11. Tests used Godot 4.7.2 stable.

## Historical CPU simulation experiment

`prototype/tests/benchmark_battle.gd` ran headless with 15,000 initial soldiers divided into 118 formations. After 60 warmup steps, it measured 300 steps of 0.05 simulation seconds each. These are the final layout results: the army fronts begin 82 meters apart, and each army's depth extends away from the opposing front so their ranks do not overlap.

| Measurement | Observed |
| --- | ---: |
| Setup | 6.610 ms |
| Simulation step p50 | 2.659 ms |
| Simulation step p95 | 3.496 ms |
| Simulation step p99 | 4.155 ms |
| Maximum step | 4.423 ms |
| Measured loop wall time | 815.688 ms |
| Shots recorded | 4,430 |
| Patriots surviving | 7,376 |
| British surviving | 7,058 |

This workload uses packed soldier state, formation-level target selection, finite ammunition, cooldowns, movement, and probabilistic distant fire. It does not allocate independent physics bodies, pathfinding agents, or skeletal animation graphs to each soldier. Headless timing provides no graphical FPS result.

## Historical GPU instancing experiment

`prototype/tests/benchmark_render.gd` rendered 15,000 primitive soldier figures in 118 MultiMesh batches through an actual Windows/OpenGL renderer on the RTX 5090. The benchmark used a continuously updated 1280 × 720 GPU SubViewport while the small desktop window was positioned outside the display. This is offscreen rendering with a real graphics driver, **not headless/dummy rendering**.

Each figure contains five boxes totaling 60 triangles. All 15,000 instances remain represented, with killed soldiers rotated into a fallen pose. The scene has flat ground, ambient illumination, a directional light, and a shallow overhead camera sweep. Directional shadows are enabled using their default distance settings; this overhead test is not a stress test of full-scene shadow coverage. MSAA, VSync, upscaling, and frame generation were disabled. The simplified battle model ran at a 20 Hz simulation cadence while instances were updated each rendered frame.

The corrected run completed without engine errors, after 120 warmup frames and 600 measured frames:

| Measurement | Observed |
| --- | ---: |
| Average offscreen frame throughput | 225.41 FPS |
| Frame interval mean | 4.436 ms |
| Frame interval p50 | 4.231 ms |
| Frame interval p95 | 5.936 ms |
| Frame interval p99 | 6.780 ms |
| Maximum frame interval | 7.569 ms |
| Script work p95 | 5.246 ms |
| Render CPU work p95 | 0.371 ms |
| Viewport GPU work p95 | 0.386 ms |
| Draw calls per frame | 119 |
| Graphics API | OpenGL 3.3.0, NVIDIA driver 610.60 |

The script-work figure includes CPU instance updates and any battle steps scheduled during that frame. GPU time measures viewport rendering, not whole-frame CPU work. These readings are different budgets and must not be presented as interchangeable FPS values. Results vary with other applications, GPU power state, camera, workload, and driver conditions.

The measured scene contains no skeletal animation, detailed character assets, smoke, terrain navigation, soldier physics bodies, city simulation, streamed world, or production materials. The game’s 1440p/60 FPS goal remains unverified. A 225 FPS primitive experiment must not be advertised as 225 FPS for the actual game or as validation of the current 5,000-combatant product limit.

Final-layout artifacts: [CPU result](benchmarks/simulation-15000.json), [GPU result with raw frame samples](benchmarks/render-15000.json), and [rendered scene capture](benchmarks/render-15000.png). These replace preliminary measurements made before the opposing depth ranks were corrected; the resulting engagement workload and casualty counts changed.

## Reproduce

### Actual small main-scene baseline

`prototype/tests/benchmark_game.gd` also instantiated the real `main.tscn`, started the Massachusetts campaign and village-defense encounter, and measured its actual main viewport at 1600 × 900. The full initial scene was present: terrain, scenery, village, UI, economy, wagon logic, and a small battle with 48 soldier slots. At sampling time 24 Patriots and 17 British soldiers were alive. The scene was running, not paused, and contained 533 nodes.

The run used OpenGL on the RTX 5090, disabled VSync and the FPS cap, and placed the desktop window outside the display. It warmed each view for at least two seconds, which also exceeded the 120-frame initial and 20-frame transition minimums. It then recorded 150 frames in overhead command and 150 in officer view. The whole corrected run took 4.52 seconds. A short headless test suite may have overlapped warmup; this was not an exclusively idle-machine laboratory test.

| Actual main-scene measurement | Overhead | Officer view |
| --- | ---: | ---: |
| Uncapped offscreen throughput | 902.05 FPS | 1,354.02 FPS |
| Frame interval mean | 1.109 ms | 0.739 ms |
| Frame interval p95 | 1.369 ms | 0.900 ms |
| Frame interval p99 | 1.515 ms | 1.372 ms |
| Render CPU time p95 | 0.911 ms | 0.429 ms |
| Viewport GPU time p95 | 0.518 ms | 0.448 ms |
| Draw calls | 691 | 189 |

These unusually high figures describe a short, uncapped **offscreen render loop with primitive assets and a very small army**. They are not a claim of sustained on-screen gameplay FPS, production quality, or performance at the current 5,000-combatant limit in the complete scene. No smoke stress, long-distance streaming traversal, large recruitment load, independent-general simulation, or extended gameplay session was measured. A visible, interactive, sustained test at the target 1440p resolution is still required.

The benchmark records both direct frame intervals and the engine's process-time monitor. The built-in monitor updates coarsely and retained a startup sample during the first sub-second trial, so that trial was discarded and minimum time-based warmup was added. Initial screenshot HUD readings such as 18 or 38 FPS therefore should not be treated as warmed steady-state measurements. The direct measured intervals and renderer timestamps above are the relevant readings for this narrow test. Overhead view submitted more draws and used more render CPU time than officer view; this identifies a useful future batching/culling comparison without justifying a broad performance conclusion.

The final baseline JSON, including raw frame arrays, is [game-small-1600x900.json](benchmarks/game-small-1600x900.json). Reproduce it with:

```powershell
godot --path . --position -10000,-10000 --resolution 1600x900 --rendering-method gl_compatibility --log-file game-baseline.log --script res://tests/benchmark_game.gd -- --frames=300 --warmup=120 --report=game-baseline.json
```

### Historical experiment reproduction commands

Run commands from the `prototype` folder with the Godot 4.7.2 console executable available as `godot`. Substitute its actual path on Windows when necessary. Choose output locations with write permission.

```powershell
godot --headless --path . --log-file battle-tests.log --script res://tests/test_battle.gd
godot --headless --path . --log-file simulation.log --script res://tests/benchmark_battle.gd -- --soldiers=15000 --steps=300
godot --path . --position -10000,-10000 --resolution 64x64 --rendering-method gl_compatibility --log-file rendering.log --script res://tests/benchmark_render.gd -- --count=15000 --frames=600 --warmup=120 --report=rendering-15000.json --capture=rendering-15000.png
```

The commands above preserve the historical 15,000-instance experiment for reproducibility; they do not prescribe game population limits. For rendering-only comparison, the tool supports `--simulate=false`, and its resolution can be changed with `--width=1600 --height=900`. Those configurations have not been measured in this report. Never add `--headless` to the rendering benchmark: the script rejects it and exits unsuccessfully rather than returning a misleading graphics result.

The render JSON contains raw per-frame arrays for frame interval, script work, simulation work, render CPU time, GPU time, and draw calls. Keep the report with the exact commit and command used. A saved image provides a useful visual check that the benchmark actually rendered its intended scene. Do not run multiple GPU benchmarks or the main game simultaneously when collecting comparable readings.

## State correctness

The battle test checks ammunition consumption, cooldown restrictions, casualty accounting, movement, controlled-officer behavior, possession continuity, pause, JSON save/load continuation, nonoverlapping army layouts with 15,000 soldiers, and atomic rejection of malformed snapshots. Invalid saves containing non-finite health, negative ammunition, invalid random state, nonpositive reloads, or corrupt/duplicate formation-cache indices are rejected before authoritative state changes.

The public `rebuild_caches()` method supports deliberate roster edits after all packed soldier arrays have been kept aligned. Recruitment and roster operations must preserve established officers and survivors’ injuries, ammunition, and reload state, and must provision new recruits through the actual economy. The updated personal-band/general integration also needs tests for the 100-member cap, transfers on promotion, loss of direct command authority, local-labor conservation, casualties, and save/load. Those new checks must not be represented as covered by the earlier performance experiments.

## Next representative performance gates

Future representative tests should use a detailed personal band of up to 100 and combined encounters up to 5,000, including independently commanded allied forces. Add terrain navigation, close-range collision, realistic character and weapon animation, smoke and muzzle flashes, full shadow coverage, a busy settlement, wagon traffic, save/load, and camera transitions before retesting at 1440p. Record percentile frame times and memory as well as averages. Compare simulation-only, rendering-only, and integrated runs so regressions can be traced to their source. The current instruction is to stop further benchmarking while the revised party and commander systems are integrated.

Godot’s [MultiMesh guidance](https://docs.godotengine.org/en/4.7/tutorials/performance/using_multimesh.html) explains why instances are grouped spatially. Its [RenderingServer reference](https://docs.godotengine.org/en/4.7/classes/class_renderingserver.html) documents separate CPU/GPU viewport timing. These facilities enable measurement; they do not guarantee a particular game’s performance.
