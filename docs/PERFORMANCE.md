# Measured game performance

## Alder Brook in Unreal 5.9 · Windows Development

These measurements cover a new Return Fare chapter in the actual Windows package. The company has 24 starting members, the settlement has six starting worksites, and the camera visits the command view, village street, farms and crossing. People and clocks run throughout. No input or save operations are dispatched. The two final views hide the HUD. No battle or large army is active.

The machine has a Ryzen 9 9950X3D2, RTX 5090 and 64 GB installed memory. D3D12 renders offscreen with VSync disabled, 100% screen percentage, fixed resolution, temporal antialiasing, 16× anisotropy and the bundled 4K quality settings. The game verifies all four PNG dimensions and completion markers in each run.

| Pixels | View | Frames | Seconds | Mean FPS | Mean ms | Median ms | P95 ms | P99 ms | Worst ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 3840 × 2160 | overview | 96 | 0.76 | 126.6 | 7.90 | 7.34 | 16.13 | 30.13 | 30.13 |
| 3840 × 2160 | village-close | 883 | 5.00 | 176.7 | 5.66 | 5.07 | 9.47 | 11.79 | 12.84 |
| 3840 × 2160 | panorama | 1,173 | 5.00 | 234.6 | 4.26 | 3.32 | 9.00 | 12.77 | 22.80 |
| 3840 × 2160 | crossing | 887 | 5.00 | 177.6 | 5.63 | 5.19 | 9.52 | 11.70 | 21.59 |
| 2560 × 1440 | overview | 2,093 | 5.00 | 418.5 | 2.39 | 2.35 | 2.92 | 3.37 | 3.92 |
| 2560 × 1440 | village-close | 2,373 | 5.00 | 474.7 | 2.11 | 1.99 | 2.75 | 4.36 | 17.91 |
| 2560 × 1440 | panorama | 2,095 | 5.00 | 419.0 | 2.39 | 2.18 | 3.07 | 7.55 | 33.22 |
| 2560 × 1440 | crossing | 1,982 | 5.00 | 396.3 | 2.52 | 2.29 | 3.57 | 6.43 | 23.64 |

Intervals use the Windows high-resolution clock between consecutive controller ticks. Average FPS is sample count divided by elapsed sample time. The first view waits at least five seconds and thirty frames before sampling. The remaining views wait one second and thirty frames. Each camera runs for at least the nominal warm-up plus five seconds, including at least 96 measured intervals. A slow launch can shorten the measured window. The first 4K overview had only 0.76 seconds of usable data. Treat it as a limited sample. Loading, screenshot writes and initial shader work can take much longer. GPU-only time, input latency and presentation pacing require separate measurements. A 60 Hz frame has a 16.67 ms budget.

The 2160p run peaked at 3,133 MiB of process working set. Whole-device samples ranged from 27,176 to 31,846 MiB with 98–100% GPU utilization. The 1440p run peaked at 1,086 MiB of process working set. Whole-device samples ranged from 1,799 to 3,225 MiB with 0–86% GPU utilization. Usage includes other applications. The process working set measures resident system memory. Whole-device usage cannot be attributed to the game alone.

### Second 4K run from the delivery folder

The second run used the same executable and quality settings. All four cameras returned a full five seconds of samples. The game peaked at 1,189 MiB of process working set. Counts, times and image hashes are in the local timing CSV. Whole-device memory was not logged for this repeat.

| View | Frames | Mean FPS | Median ms | P95 ms | P99 ms | Worst ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| overview | 1608 | 321.64 | 3.013 | 3.645 | 4.771 | 29.283 |
| village-close | 1980 | 396.03 | 2.503 | 2.892 | 3.086 | 3.714 |
| panorama | 1737 | 347.31 | 2.851 | 3.285 | 3.541 | 3.874 |
| crossing | 1845 | 369.01 | 2.671 | 3.138 | 3.411 | 3.884 |

The slowest 99th percentile in this repeat was 4.77 ms, with one overview interval reaching 29.28 ms. This exceeds the 16.67 ms frame budget. The full-size village frames are suitable for checking detail and UI readability. Short automated camera runs do not demonstrate sustained on-screen play, combat performance or the planned 5,000-person scale.

### Earlier hitch

Before the final scenery pass, a one-second warm-up at 4K produced an opening 64-frame sample at 22.31 FPS with a worst interval of 488.38 ms. The following two views averaged 192.11 and 159.74 FPS. Another process had reserved about 29 GiB of dedicated GPU memory before that test. A subsequent 1440p run averaged 160.73, 179.01 and 170.54 FPS. The new protocol separates more startup work from the sustained sample. Resource contention and pipeline creation both warrant investigation. A longer warm-up does not fix a cold-start hitch. Recheck on an idle machine before treating any of these values as a performance guarantee.

## The village at work · 0.6 development measurement

The first warmed 0.6 candidate ran on the Ryzen 9 9950X3D2 and RTX 5090 in Godot 4.7.2, Windows OpenGL, 2560 × 1440 at full resolution, VSync disabled. A 41.015-second run captured 8,229 post-draw intervals across five scenarios. Of those, 8,228 met the 16.67 ms budget. The single 32.841 ms stall occurred during officer movement. Its cause remains open.

| Scenario | Frames | Median ms | 95th ms | 99th ms | Max ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Village | 1,058 | 4.230 | 6.793 | 7.112 | 9.388 |
| Work book | 873 | 3.359 | 4.253 | 5.957 | 6.359 |
| Loaded wagon | 1,802 | 3.835 | 6.823 | 8.025 | 10.158 |
| Overhead defense | 1,010 | 6.773 | 9.555 | 10.865 | 12.117 |
| Officer movement | 3,486 | 5.304 | 7.641 | 8.622 | 32.841 |

The defense activated 50 nearby troop rigs, including seven fallen figures, and 19 civilian rigs. The route used two draft horses, moving goods and the real story ledger. The 19 workers dropped to 18 and recovered to 19 during the live staffing test. The scene had 726 grain instances, 67 near canopies and 6 haystacks. Windows sampled peak working set of 405.93 MiB during timed phases and 422.57 MiB overall. Peak timed private bytes reached 588 MiB.

This instrumented offscreen release preceded the final 0.6 interface, horse colors and placement fixes. It was staged from the 0.6 working tree before commit 096aca6. Values cover rendered intervals with no display or input latency measurement. Unreal, full-scale battles and long-duration stability need independent measurements.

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
