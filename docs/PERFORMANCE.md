# Measured game performance

## Unreal 0.29 · Hold the Clearing

Both short offscreen runs used Direct3D 12 with audio and VSync off. The 4K Ultra figures are from an earlier 0.29 package on the NVIDIA GeForce RTX 5090. Its build input manifest SHA-256 was b6f76d9c7aafcc4c8b6fa647851b35645beb3ba58a5ce0cf854fdd7583f5b52f. The final package adds depot aid, a slightly wider hospital camera, a patrol reminder and tests. A separate workload occupied the RTX during final visual verification. The 720p measurements use the integrated AMD Radeon adapter at reduced settings. The builds, workloads and presets differ. The scene clock is held for repeatability. The figures describe these views only. A moving camera, a long campaign or a larger battle can perform differently.

| View | Resolution | Samples | Mean FPS | Median ms | 95th percentile ms | 99th percentile ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Captured stores | 3840 × 2160 | 795 | 158.90 | 6.267 | 6.950 | 7.179 |
| Officer firing | 3840 × 2160 | 590 | 117.82 | 8.478 | 9.225 | 9.526 |
| A family asks for help | 3840 × 2160 | 866 | 173.01 | 5.773 | 6.367 | 6.594 |
| Field hospital | 3840 × 2160 | 869 | 173.63 | 5.755 | 6.373 | 6.614 |
| Captured stores | 1280 × 720 | 96 | 8.58 | 116.592 | 118.685 | 121.106 |
| Officer firing | 1280 × 720 | 96 | 3.60 | 277.481 | 283.426 | 289.173 |
| A family asks for help | 1280 × 720 | 96 | 5.14 | 193.810 | 207.176 | 216.509 |
| Field hospital | 1280 × 720 | 96 | 5.28 | 189.257 | 193.490 | 196.028 |

For the 4K preset run the [measurement script](../production/Revolutionary/Tools/Release/Measure-Village.ps1) with **-Journey Birch -HomeFront -Height 2160 -Ultra** and paths to the package, fresh output folder and GPU lease. The first camera shows the supply choice, the second shows Nathaniel firing after the scouts' volley. The final two show the same household before and after the hospital opens. All four views check the restored game state. The final 439-file build input manifest has SHA-256 `718600ae9bfd8cd7efd25b468eeea190521e04642dd9707ba9a4cf528cc40314`.

## Unreal 0.28 · A Rider for Alder Brook

Short offscreen Direct3D 12 measurements from the Windows 5.9 Development package. The first three views show Sawyer marching, Josiah in the saddle and the request in the yard. The last view follows the men on foot on integrated graphics. The 4K run follows the column through arrival at the firing line.

On the RTX 5090 the four views averaged **79.23 to 89.66 FPS** with the 4K Ultra preset and 100% resolution. The integrated AMD Radeon adapter was much slower. It was used for visual inspection while a separate workload occupied the RTX. The other process was active during testing, so neither run represents an isolated hardware comparison. These are fixed camera samples with audio off, VSync off and a staged clock. Do not infer performance for long sessions, large battles or normal camera movement.

| View | Resolution | Samples | Mean FPS | Median ms | 95th percentile ms | 99th percentile ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| On patrol | 3840 × 2160 | 397 | 79.23 | 12.676 | 17.739 | 21.533 |
| Riding to town | 3840 × 2160 | 405 | 80.97 | 12.467 | 17.899 | 20.214 |
| At the depot | 3840 × 2160 | 449 | 89.66 | 11.094 | 16.655 | 18.670 |
| At the firing line | 3840 × 2160 | 404 | 80.65 | 12.225 | 17.813 | 20.821 |
| On patrol | 1280 × 720 | 96 | 7.96 | 125.062 | 132.878 | 138.531 |
| Riding to town | 1280 × 720 | 96 | 7.09 | 140.794 | 145.386 | 151.620 |
| At the depot | 1280 × 720 | 96 | 7.61 | 131.221 | 136.653 | 137.435 |
| Relief column | 1280 × 720 | 96 | 6.99 | 142.839 | 146.976 | 151.852 |

Use Measure-Village.ps1 with **-Journey Birch -Riders -AfterRelief -Height 2160 -Ultra** for the RTX run. The integrated run used **-BirchFrames -Riders -graphicsadapter=1**, 1280 × 720, 100% render scale, temporal anti-aliasing, medium shadows, textures and foliage, and low effects. Adapter indices depend on the PC.

These captures use input SHA-256 8011aa6d5eaacf2857268035556630f3922d4b96a89d90ac39b2cb54b20a50c5. The final package changes only the saved coordinate comparison in Ranging.h and its regression test. The rendered scene, camera and settings are identical.

## Unreal 0.27.1 · The British Hunt

The final release rendered both trails offscreen at 1280 × 720 on the integrated AMD Radeon Graphics adapter. The RTX 5090 was busy with another workload. The Windows 5.9 Development build used Direct3D 12, 100% resolution, VSync off, temporal anti-aliasing, medium shadows, textures and foliage, and low effects. Audio was disabled for both runs. The RTX workload may also have affected these measurements.

| Trail | View | Samples | Mean FPS | Median ms | 95th percentile ms | 99th percentile ms |
|---|---|---:|---:|---:|---:|---:|
| Birch Bend | Looking back | 96 | 2.29 | 437.310 | 446.450 | 455.610 |
| Birch Bend | The pursuit | 96 | 6.46 | 155.179 | 161.187 | 168.000 |
| Birch Bend | Sawyer at the fork | 96 | 7.16 | 139.675 | 145.291 | 148.240 |
| Birch Bend | Covering his flank | 96 | 3.42 | 292.391 | 299.291 | 302.500 |
| West Hollow | Looking back | 96 | 3.22 | 309.939 | 317.635 | 333.160 |
| West Hollow | The pursuit | 96 | 6.46 | 154.894 | 160.278 | 162.819 |
| West Hollow | Sawyer at the fork | 96 | 6.95 | 143.449 | 152.055 | 155.043 |
| West Hollow | Covering his flank | 96 | 3.07 | 326.555 | 349.199 | 397.517 |

These numbers cover warmed-up rendering at four scripted checkpoints with the simulation held. Each view passed a save and restore check. The integrated adapter is too slow for live combat on these settings. Wait until the discrete graphics card is available before playing. The 1440p and 4K launchers passed preset and save checks. Their frame rates on this final build are unmeasured.

Use **-BirchFrames -RoadContact** for the two encounters and add **-WestHollow** for the western route. The 418 project inputs have manifest SHA-256 e66980cbe7758b48271138f87d23abfc82bd285b14eb735cd9d6a2f9bc483831.

## Unreal 0.26.1 · West Hollow

Windows Development build with Unreal 5.9 and Direct3D 12 on a GeForce RTX 5090. The 1440p run used Birch Bend and the regular launcher settings. The 2160p run used West Hollow at 4K Ultra and opened the independent command review. Both used 100% screen percentage, dynamic resolution off and VSync off. These are offscreen, silent measurements of predetermined views after warm-up. Because both the scene and quality settings differ, the two runs cannot isolate the cost of resolution.

| Output | View | Samples | Mean FPS | Median ms | 95th percentile ms | 99th percentile ms |
|---|---|---:|---:|---:|---:|---:|
| 1440p | Taking aim | 1003 | 200.4 | 4.965 | 5.584 | 6.149 |
| 1440p | Opening volley | 1407 | 281.26 | 3.514 | 4.237 | 4.604 |
| 1440p | Turning the wagon | 1523 | 304.45 | 3.212 | 4.049 | 4.347 |
| 1440p | Depot petition | 1624 | 324.8 | 3.034 | 3.719 | 4.175 |
| 2160p | Taking aim | 563 | 112.43 | 8.85 | 9.927 | 10.416 |
| 2160p | Opening volley | 681 | 136.18 | 7.327 | 8.064 | 8.581 |
| 2160p | Turning the wagon | 700 | 140 | 7.122 | 7.858 | 8.19 |
| 2160p | Daniel’s commission | 870 | 173.85 | 5.727 | 6.506 | 6.704 |

The first view checks the officer's aim, the second checks the escorted wagon after the opening shot, the third checks a full load on the return, and the fourth checks the lodge and depot. The timing covers drawing each scene with the simulation held at the corresponding checkpoint. Actual travel, large formations and human input can produce different results.

To repeat these measurements, run [Measure-Village.ps1](../production/Revolutionary/Tools/Release/Measure-Village.ps1) separately with **-Journey Birch -Height 1440**, then **-Journey Birch -WestHollow -ReviewOrders -Height 2160 -Ultra**, using new output folders. The recorded input manifest SHA-256 is 655abd8356ee0bc75766e4bf8cd226054dc3bc12a39d365b7435ff10743c5a8b.

## Unreal 0.25 · Birch Road

The packaged Unreal 5.9 Windows Development game rendered four scripted checkpoints offscreen at 1280 × 720. D3D12 used the integrated AMD Radeon Graphics adapter and driver 25.10.36. Each view recorded 96 frames after warm-up at 100% screen percentage with medium shadows, textures and foliage, low effects, temporal anti-aliasing and no sound. The input manifest SHA-256 is c438c7d97f6ffa132c06107385fd8baedf144d1d78a161816c721b107eee663c.

| View | Mean FPS | Median ms | 95th percentile ms | 99th percentile ms |
|---|---:|---:|---:|---:|
| Officer aiming from cover | 5.14 | 194.883 | 203.890 | 208.240 |
| Opening volley from above | 7.78 | 128.684 | 132.749 | 134.357 |
| Wagon on the return trail | 7.63 | 131.665 | 136.221 | 137.127 |
| Lodge at the depot | 9.12 | 110.240 | 114.223 | 115.608 |

**The integrated adapter is too slow for real-time combat at these settings.** The RTX 5090 was busy with another job and had less than 1 GB of free video memory. This build has no measured 1440p or 4K result on the dedicated card. Use [Measure-Village.ps1](../production/Revolutionary/Tools/Release/Measure-Village.ps1) with **-Journey Birch -Height 1440** and then **-Journey Birch -Height 2160** in separate output directories when the card is free.

All four state checks passed. The reticle lined up with an escort, the opening shot triggered four scouts to fire, the tow reached the turn and the blue flag appeared on the lodge after delivery. The return image shows scouts overlapping the wagon and horses at the turn. The musket grips, smoke and fallen log clearance also need work.

## Unreal 0.24 · The Long Watch

Four views rendered in the packaged Unreal 5.9 Windows Development game using the integrated AMD Radeon Graphics adapter, D3D12 driver 25.10.36, 1280 × 720 offscreen at 100% screen percentage with medium shadows, textures and foliage, TAA and no sound. The game logged 96 samples per view after warm-up. The camera checked a scripted encounter with fixed simulation checkpoints. The source input manifest SHA-256 is 36d912fa8c8aeb1b39ccffbbe5c873d9bb24b8400227538c10789914fefa5742.

| Capture | Mean FPS | Median ms | 95th percentile ms | 99th percentile ms |
|---|---:|---:|---:|---:|
| Isaac at the muster post | 7.38 | 135.065 | 144.391 | 149.613 |
| Three completed works | 9.56 | 104.875 | 109.948 | 112.018 |
| Aiming across the bridge | 3.36 | 297.410 | 308.537 | 313.482 |
| Company volley | 6.73 | 147.947 | 155.457 | 163.209 |

**This adapter is too slow for combat on these settings.** A separate job kept the RTX 5090 nearly full. The Windows software renderer timed out on the first view. Using the AMD adapter let us inspect the HUD and camera while leaving the other job running. All four game checks passed. The first-person view confirms the aim point after an officer handoff. Six shots in the last view reduced the British line from ten to eight. The musket poses still need hand alignment and the muzzle effects are temporary.

The regular launcher uses the system's preferred adapter. For a follow-up on an available RTX 5090 use Measure-Village.ps1 with **-Journey Patrol -Height 1440**, then **-Journey Patrol -Height 2160**, in separate runs with fresh output directories. There is no measured 0.24 RTX performance result yet.

## Unreal 0.23 · A Winter Share

The editor, gameplay checks and isolated Windows checks use headless rendering. The graphics card was already at 100 percent load with about 700 MiB free while the game was offline. No new FPS figure is available. Use **-Journey Winter** with [Measure-Village.ps1](../production/Revolutionary/Tools/Release/Measure-Village.ps1) to capture the first meeting, Thomas on the westbound route, the missed share and the late receipt. Only the second view advances the simulation. Run 1440p and 2160p separately.

A CPU layout check measured 695 text rows with the engine's regular and bold Roboto fonts at four display scales, including 1440p and 2160p. All fit the specified widths. This check leaves actual rendering, clipping and perceived readability to a display pass.

## Unreal 0.22 · The Second Visit

The Windows tests ran headless. Before a rendering pass, the RTX 5090 showed 100 percent utilization with about 700 MiB free and system commit was at 96 percent. A new render run was deferred to keep the machine available. No 0.22 FPS result is claimed. When resources are free, run [Measure-Village.ps1](../production/Revolutionary/Tools/Release/Measure-Village.ps1) with **-Journey Promise -Height 1440** and then **-Height 2160** in separate output folders. Check the return march, both household answers and the receipt. Only the march advances the clock.

## Unreal 0.21 · Orchard Ridge

At 1440p Standard, 8 of 16 views stayed at or below the 16.67 ms p99 budget. At native 4K Standard, 8 of 12 did. The initial 1440p Ridge pass averaged 8.70 FPS. After the game renderer exited, a separate device sample still showed 99 percent utilization and 30,307 MiB in use. The 1440p repeat averaged 107.46 FPS. Both passes are included. The 4K pass ran under different background load and cannot be used to conclude that raising resolution improves performance.

These are short, offscreen Development measurements with competing workloads on this PC. They do not establish sustained 60 FPS during interactive play.

The machine rendered D3D12 at 100 percent resolution on an RTX 5090. Every sequence has four checkpoints. The climb uses the starting company of 24. The agreement holds simulation time. The two-person repair and the reopened square continue the local economy. The separate crossing sequence includes officer control and the outcome of a small defense. The 100-person trips were CPU tests.

| Journey | Mode | Frames | Seconds | Mean FPS | Views in budget | Worst ms | Peak process MiB | Adapter MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Harvest | 2160p Standard | 2,216 | 20.0 | 110.7 | 4/4 | 25.77 | 1,805 | 30,196–31,357 |
| Mill Road | 1440p Standard | 2,483 | 20.0 | 124.0 | 3/4 | 23.18 | 1,461 | 30,180–31,064 |
| Grain orders | 2160p Standard | 2,160 | 20.0 | 107.9 | 3/4 | 23.55 | 1,934 | 30,180–31,365 |
| Orchard Ridge | 1440p Standard | 384 | 44.1 | 8.7 | 0/4 | 288.90 | 1,928 | 30,807–32,017 |
| Orchard Ridge repeat | 1440p Standard | 2,151 | 20.0 | 107.5 | 2/4 | 19.97 | 1,456 | 30,186–31,048 |
| Orchard Ridge | 2160p Standard | 1,719 | 20.0 | 85.9 | 1/4 | 68.64 | 1,937 | 30,326–31,467 |
| Crossing defense | 1440p Standard | 5,547 | 48.0 | 115.5 | 3/4 | 33.04 | 1,463 | 30,196–31,069 |

Process memory is peak working set. Adapter memory includes all applications. FPS is the sampled frame count divided by summed frame time. Each view has to pass separately. The full data archive includes frame summaries, scene checks and device samples.

### Frame times in milliseconds

| View | Mode | Frames | Median | p95 | p99 | Max |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| farm-survey | 2160p Standard | 576 | 8.79 | 13.01 | 14.57 | 17.02 |
| farm-raising | 2160p Standard | 590 | 8.47 | 13.60 | 14.89 | 16.55 |
| august-field | 2160p Standard | 567 | 8.62 | 13.67 | 15.49 | 22.50 |
| grain-cart | 2160p Standard | 483 | 10.02 | 14.93 | 16.61 | 25.77 |
| mill-road | 1440p Standard | 642 | 7.84 | 12.74 | 15.49 | 22.81 |
| mill-approach | 1440p Standard | 403 | 11.82 | 17.40 | 19.93 | 23.18 |
| mill-square | 1440p Standard | 604 | 8.34 | 12.91 | 14.89 | 16.01 |
| return-account | 1440p Standard | 834 | 5.61 | 9.99 | 12.17 | 15.84 |
| grain-orders | 2160p Standard | 559 | 8.84 | 13.29 | 14.42 | 15.89 |
| mill-relief | 2160p Standard | 480 | 9.92 | 15.87 | 18.78 | 23.55 |
| freight-road | 2160p Standard | 494 | 9.81 | 15.09 | 16.33 | 19.12 |
| home-receipt | 2160p Standard | 627 | 8.10 | 11.97 | 13.69 | 17.78 |
| ridge-march | 1440p Standard | 96 | 212.19 | 262.62 | 288.90 | 288.90 |
| reed-accord | 1440p Standard | 96 | 66.28 | 77.71 | 82.30 | 82.30 |
| road-crew | 1440p Standard | 96 | 77.55 | 89.84 | 105.36 | 105.36 |
| orchard-square | 1440p Standard | 96 | 95.48 | 105.33 | 116.98 | 116.98 |
| ridge-march (repeat) | 1440p Standard | 469 | 10.17 | 16.11 | 18.67 | 19.97 |
| reed-accord (repeat) | 1440p Standard | 635 | 7.96 | 12.17 | 14.48 | 16.82 |
| road-crew (repeat) | 1440p Standard | 535 | 9.14 | 13.78 | 15.41 | 17.93 |
| orchard-square (repeat) | 1440p Standard | 512 | 9.48 | 14.80 | 17.54 | 18.61 |
| ridge-march | 2160p Standard | 387 | 12.70 | 18.17 | 23.27 | 25.36 |
| reed-accord | 2160p Standard | 503 | 9.72 | 13.96 | 15.83 | 18.41 |
| road-crew | 2160p Standard | 432 | 11.39 | 16.41 | 18.31 | 21.68 |
| orchard-square | 2160p Standard | 397 | 12.22 | 17.73 | 21.82 | 68.64 |
| approach | 1440p Standard | 1751 | 6.86 | 11.83 | 13.88 | 17.80 |
| lieutenant | 1440p Standard | 614 | 19.35 | 25.42 | 28.37 | 33.04 |
| hold | 1440p Standard | 1861 | 6.36 | 10.39 | 13.31 | 19.79 |
| withdrawal | 1440p Standard | 1321 | 8.96 | 13.63 | 15.36 | 18.35 |

To repeat the branch, use [Measure-Village.ps1](../production/Revolutionary/Tools/Release/Measure-Village.ps1) with a fresh output directory, the packaged game directory, the shared lock path and **-Journey Ridge -Height 1440**. Choose **-Height 2160** for 4K. Use one rendering pass at a time. Match build input SHA-256 `c438d575e81470e383267183d7a1a2a89928485426ed66e85ed4fe38ac8fbaac` before comparing.

## Unreal 0.20 · A Cart for Two Towns

Use **1440p Standard** for the trial. The new journey held a 16.67 ms 99th percentile budget in all four views at 1440p. Across the farm, road, crossing and order sequences, 11 of 16 Standard 1440p views cleared that bar. The first Mill Road view fell to 6.1 FPS. The grain register reached only 24.08 FPS in the 4K run. Neither setting sustained 60 FPS throughout.

The packaged Windows development build ran offscreen in D3D12 at 100 percent screen resolution on the RTX 5090. The seven runs used the same game source and Standard preset. They measured 20,430 frame intervals. Memory in the last column includes other processes on the adapter. Shared load varied between runs, with some 1440p results slower than 4K. The runs cannot isolate the cost of resolution.

| Journey | Height | Seconds | Mean FPS | Views within p99 budget | Worst ms | Peak game MiB | Adapter MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Harvest | 1440 | 20.0 | 139.0 | 3/4 | 26.36 | 1,453 | 30,335–31,144 |
| Harvest | 2160 | 20.0 | 130.7 | 4/4 | 16.41 | 1,805 | 30,329–31,718 |
| Mill Road | 1440 | 45.7 | 33.7 | 1/4 | 272.36 | 1,712 | 30,946–31,746 |
| Mill Road | 2160 | 20.0 | 147.5 | 3/4 | 32.14 | 1,936 | 30,310–31,901 |
| Orders | 1440 | 20.0 | 173.3 | 4/4 | 14.95 | 1,205 | 21,311–31,699 |
| Orders | 2160 | 20.0 | 56.2 | 0/4 | 68.87 | 2,344 | 31,038–31,822 |
| Crossing | 1440 | 48.0 | 123.8 | 3/4 | 30.28 | 1,448 | 30,300–31,180 |

The order journey uses 18 company members and one independent force. It shows the paused register, live local and westbound carts, and the receipt after delivery. The harvest covers a site survey, construction, three workers, the crop and the first loaded cart. Mill Road covers 24 people, officer travel and two trading states. The crossing includes live command, an officer and the end of the defense. Warmup, accelerated transitions and screenshot writes are outside the timing windows. Each checkpoint collected at least 96 intervals over five seconds or more, with twelve seconds or more in the crossing scenes.

Reproduce with [Measure-Village.ps1](../production/Revolutionary/Tools/Release/Measure-Village.ps1). Run one GPU job at a time with a new output folder per journey. Select Orders, Harvest, Mill or Stand with height 1440, then Orders, Harvest or Mill at 2160. This build has no verified 4K Ultra result or large-battle benchmark.

## Unreal 0.19 · The First Harvest

Windows 11, Unreal Engine 5.9 Development, D3D12, Ryzen 9 9950X3D2 and GeForce RTX 5090. Offscreen, uncapped, one game process at a time with an isolated profile. Each game requested 100% screen percentage at 3840 × 2160 or 2560 × 1440. Dynamic resolution and motion blur were off. Ultra adds five directional shadow cascades, contact shadows and higher quality groups. The runs checked the Ultra shadow preset, shadow resolution and screen percentage in the engine. The survey holds the local clock. The camera follows the live simulation outdoors.

Harvest measures a live 3D survey with the book open, two builders raising the barn, three people tending the August crop and a cart carrying twelve food away from the field. This run has 18 company members, a separate independent force and the active campaign calendar. Crossing measures a live approach, the officer view, a stand on the bridge and the withdrawal. Mill Road follows 24 people up the rise, a walk into town as their lieutenant, the trade square and an account held open on return. Movement between sampled stretches runs in accelerated native ticks and is excluded from measurement. Warmup, launch and PNG writing are excluded.

| Output | Scenario | Seconds | FPS | Views with p95 ≤16.67 ms | p99 ≤16.67 ms | Worst ms | Peak game MiB | Adapter MiB | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4K Ultra | Harvest | 20.0 | 136.3 | 4/4 | 4/4 | 16.42 | 1,329 | 18,925–28,867 | 99–100% |
| 4K Ultra | Mill Road | 49.0 | 7.8 | 0/4 | 0/4 | 180.48 | 2,583 | 30,502–31,729 | 100–100% |
| 1440p Standard | Harvest | 20.0 | 181.1 | 4/4 | 4/4 | 12.45 | 1,238 | 22,598–31,713 | 95–100% |
| 1440p Standard | Mill Road | 20.0 | 137.3 | 4/4 | 4/4 | 16.58 | 1,226 | 30,326–31,425 | 99–100% |
| 1440p Standard | Crossing | 48.0 | 130.8 | 3/4 | 3/4 | 23.54 | 1,199 | 30,326–31,439 | 99–100% |
| 4K Standard | Crossing | 48.0 | 94.5 | 3/4 | 3/4 | 24.60 | 1,830 | 30,356–31,680 | 99–100% |
| 4K Ultra | Mill Road repeat | 35.6 | 10.8 | 0/4 | 0/4 | 145.42 | 2,373 | 30,296–31,504 | 99–100% |

FPS uses all sampled frame intervals divided by their total duration. Each p95 and p99 column counts views that met the threshold independently. Whole-adapter observations include other software on the PC. Peak game RAM is the process working set. Frame intervals include CPU scheduling and GPU contention. Runs across presets occurred at different times under shared load. Use the readings below for this machine under the measured load. They do not isolate the game’s own video memory or the cost of each setting.

### Per-view intervals

| Output | View | Frames | Median ms | p95 ms | p99 ms | Worst ms | FPS |
|---|---|---:|---:|---:|---:|---:|---:|
| 2160p Ultra | farm-survey | 929 | 5.28 | 6.40 | 9.99 | 11.31 | 185.5 |
| 2160p Ultra | farm-raising | 684 | 6.42 | 11.58 | 13.78 | 14.86 | 136.7 |
| 2160p Ultra | august-field | 633 | 7.26 | 12.44 | 14.02 | 16.42 | 126.5 |
| 2160p Ultra | grain-cart | 482 | 10.34 | 13.48 | 14.98 | 16.16 | 96.3 |
| 2160p Ultra | mill-road | 96 | 149.81 | 164.24 | 172.27 | 172.27 | 6.7 |
| 2160p Ultra | mill-approach | 96 | 152.45 | 164.55 | 180.48 | 180.48 | 6.5 |
| 2160p Ultra | mill-square | 96 | 127.61 | 147.84 | 158.03 | 158.03 | 7.6 |
| 2160p Ultra | return-account | 96 | 76.50 | 84.75 | 94.14 | 94.14 | 13.0 |
| 1440p Standard | farm-survey | 893 | 5.24 | 8.54 | 9.62 | 11.88 | 178.5 |
| 1440p Standard | farm-raising | 979 | 4.77 | 8.34 | 9.54 | 12.45 | 195.8 |
| 1440p Standard | august-field | 974 | 4.86 | 8.26 | 9.58 | 11.55 | 194.7 |
| 1440p Standard | grain-cart | 779 | 6.74 | 9.65 | 10.39 | 12.42 | 155.6 |
| 1440p Standard | mill-road | 705 | 7.27 | 10.17 | 11.96 | 13.74 | 140.8 |
| 1440p Standard | mill-approach | 461 | 10.50 | 14.31 | 15.46 | 16.58 | 92.2 |
| 1440p Standard | mill-square | 675 | 7.65 | 10.12 | 11.46 | 13.14 | 134.8 |
| 1440p Standard | return-account | 907 | 5.05 | 8.48 | 9.41 | 11.34 | 181.3 |
| 1440p Standard | approach | 1955 | 6.03 | 8.85 | 9.95 | 12.55 | 162.9 |
| 1440p Standard | lieutenant | 747 | 15.65 | 19.05 | 20.23 | 23.54 | 62.2 |
| 1440p Standard | hold | 2124 | 5.32 | 8.63 | 9.82 | 13.63 | 177.0 |
| 1440p Standard | withdrawal | 1457 | 8.31 | 11.04 | 12.91 | 14.48 | 121.4 |
| 2160p Standard | approach | 1291 | 9.09 | 11.88 | 13.28 | 16.84 | 107.5 |
| 2160p Standard | lieutenant | 668 | 18.02 | 20.92 | 22.29 | 24.60 | 55.6 |
| 2160p Standard | hold | 1464 | 8.26 | 10.64 | 12.16 | 14.37 | 122.0 |
| 2160p Standard | withdrawal | 1118 | 10.42 | 14.30 | 15.62 | 16.63 | 93.1 |
| 2160p Ultra repeat | mill-road | 96 | 125.05 | 135.53 | 145.42 | 145.42 | 8.0 |
| 2160p Ultra repeat | mill-approach | 96 | 94.07 | 101.73 | 110.25 | 110.25 | 10.6 |
| 2160p Ultra repeat | mill-square | 96 | 91.59 | 102.57 | 109.14 | 109.14 | 10.8 |
| 2160p Ultra repeat | return-account | 96 | 58.38 | 70.29 | 74.42 | 74.42 | 16.8 |

Test with Tools/Release/Measure-Village.ps1, as described in the [Windows project guide](../production/Revolutionary/README.md). Use -Journey Harvest, Mill or Stand. Add -Ultra for the enhanced preset. Source input SHA-256 is `372de47a5236309da97bb5c1ecbddf547adc9653ab5bc46688d747b5e44d4f7f`.

### Gameplay budget

Of the 12 views at 1440p, 11 met the 16.67 ms p99 target. The slowest was lieutenant at 20.23 ms. At that resolution, the four harvest views averaged 181.1 FPS and the crossing averaged 130.8 FPS. The harvest sequence at 4K Ultra averaged 136.3 FPS. Its first view holds the local clock while the last three run live.

The first 4K Ultra Mill Road run averaged 7.8 FPS, with 31,729 MiB used on the adapter at peak. The same settings on repeat averaged 10.8 FPS. Both runs are included. The 5.8 editor compilation overlapped the opening measurements. The first 4K Ultra crossing attempt missed the third duty checkpoint at tick 1,585, five ticks into recovery. The game wrote its images and timings, but the scenario verifier rejected the sequence. The timing tables above include only accepted runs. The frame archive separately preserves the readings from every rejected attempt. Counters include all graphics applications on this PC and cannot establish which one caused a stall.

Both 4K Ultra attempts completed the defense earlier than the third camera checkpoint. The capture requires at least 96 frames per view. Under low frame rates those frames take longer while the village continues in real time. The verifier required the worker to remain on duty until after view three. The offline guide shows the first 4K attempt at the moment just after the crossing held. These measurements remain informative about stutter, even though the scene changed too early for a like-for-like comparison.

| Excluded 4K run | Third checkpoint tick | Recovery tick | Officer FPS | Officer p99 ms |
|---|---:|---:|---:|---:|
| stand4k | 1585 | 1580 | 9.62 | 119.30 |
| standretry4k | 1690 | 1580 | 4.21 | 272.84 |

Across both resolutions, 18 of 28 windows met the p99 target over 20,693 measured intervals. Shared system load varied during the session. Recheck the slowest moving views with a stable background workload before increasing the rendered population. These measurements cover the current village and company scenes. They establish no performance guarantee for 100 active people or larger battles.

## Unreal 0.18 · Mill Road

Windows 11, Unreal Engine 5.9 Development, D3D12, Ryzen 9 9950X3D2 and GeForce RTX 5090. Offscreen, uncapped, one game process at a time with an isolated profile. Each game requested 100% screen percentage at 3840 × 2160 or 2560 × 1440. Dynamic resolution and motion blur were off. Ultra adds five directional shadow cascades, contact shadows and higher quality groups. The runs checked the Ultra shadow preset, shadow resolution and screen percentage in the engine. The War Council holds the local clock. The camera follows the live simulation outdoors.

War Council measures the open book, an outbound consignment and two endings played from the same saved decision. These four views use a held village clock and 18 people in the company. The decision sequence runs between captures and is excluded from its frame intervals. Crossing measures a live approach, the officer view, a stand on the bridge and the withdrawal. Mill Road follows 24 people up the rise, a walk into town as their lieutenant, the trade square and an account held open on return. Movement between sampled stretches runs in accelerated native ticks and is excluded from measurement. Warmup, launch and PNG writing are excluded.

| Output | Scenario | Seconds | FPS | Views with p95 ≤16.67 ms | p99 ≤16.67 ms | Worst ms | Peak game MiB | Adapter MiB | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4K Ultra | Mill Road | 20.0 | 164.2 | 4/4 | 4/4 | 9.76 | 1,317 | 26,076–27,590 | 1–99% |
| 4K Ultra | Crossing | 48.0 | 80.3 | 2/4 | 1/4 | 336.75 | 2,635 | 30,449–31,753 | 99–100% |
| 4K Ultra | War Council | 20.0 | 74.8 | 3/4 | 0/4 | 91.36 | 2,351 | 30,207–31,716 | 99–100% |
| 1440p Standard | Mill Road | 33.0 | 123.5 | 3/4 | 3/4 | 317.36 | 1,818 | 26,639–31,757 | 2–100% |
| 1440p Standard | Crossing | 48.0 | 111.7 | 2/4 | 1/4 | 34.51 | 1,201 | 17,076–31,630 | 27–100% |
| 1440p Standard | War Council | 20.0 | 122.6 | 4/4 | 4/4 | 14.55 | 1,206 | 30,073–31,177 | 99–100% |
| 4K Standard | Crossing | 48.0 | 94.6 | 3/4 | 3/4 | 30.08 | 1,798 | 30,175–31,489 | 99–100% |
| 1440p Standard | Mill Road repeat | 20.0 | 208.8 | 3/4 | 3/4 | 24.24 | 1,229 | 2,576–27,151 | 1–100% |

FPS uses all sampled frame intervals divided by their total duration. Each p95 and p99 column counts views that met the threshold independently. Whole-adapter observations include other software on the PC. Peak game RAM is the process working set. Frame intervals include CPU scheduling and GPU contention. Runs across presets occurred at different times under shared load. Use the readings below for this machine under the measured load. They do not isolate the game’s own video memory or the cost of each setting.

### Per-view intervals

| Output | View | Frames | Median ms | p95 ms | p99 ms | Worst ms | FPS |
|---|---|---:|---:|---:|---:|---:|---:|
| 2160p Ultra | mill-road | 802 | 6.19 | 7.08 | 7.51 | 8.20 | 160.3 |
| 2160p Ultra | mill-approach | 627 | 7.96 | 8.92 | 9.24 | 9.76 | 125.3 |
| 2160p Ultra | mill-square | 846 | 5.86 | 6.75 | 7.17 | 7.52 | 169.2 |
| 2160p Ultra | return-account | 1010 | 4.91 | 5.58 | 5.91 | 6.15 | 201.8 |
| 2160p Ultra | approach | 957 | 11.44 | 15.59 | 33.77 | 336.75 | 79.7 |
| 2160p Ultra | lieutenant | 671 | 17.46 | 20.58 | 21.78 | 23.84 | 55.9 |
| 2160p Ultra | hold | 1311 | 9.09 | 11.93 | 13.71 | 15.87 | 109.2 |
| 2160p Ultra | withdrawal | 918 | 12.80 | 17.38 | 18.37 | 131.22 | 76.4 |
| 2160p Ultra | war-council | 349 | 13.16 | 16.77 | 73.91 | 91.36 | 69.7 |
| 2160p Ultra | sixth-wagon | 380 | 13.08 | 16.35 | 17.78 | 19.14 | 75.9 |
| 2160p Ultra | crown-victory | 386 | 13.06 | 16.24 | 17.56 | 18.26 | 77.2 |
| 2160p Ultra | independence | 384 | 12.96 | 16.50 | 17.83 | 18.55 | 76.6 |
| 1440p Standard | mill-road | 96 | 209.39 | 273.02 | 317.36 | 317.36 | 5.3 |
| 1440p Standard | mill-approach | 903 | 5.51 | 6.26 | 6.67 | 7.22 | 180.5 |
| 1440p Standard | mill-square | 1402 | 3.55 | 4.16 | 4.53 | 5.17 | 280.2 |
| 1440p Standard | return-account | 1673 | 2.61 | 5.24 | 7.66 | 21.18 | 334.5 |
| 1440p Standard | approach | 2128 | 5.20 | 9.76 | 12.12 | 18.33 | 177.3 |
| 1440p Standard | lieutenant | 771 | 16.05 | 21.51 | 24.36 | 26.06 | 64.2 |
| 1440p Standard | hold | 1458 | 7.29 | 14.75 | 17.03 | 24.42 | 121.4 |
| 1440p Standard | withdrawal | 1005 | 12.15 | 17.65 | 20.97 | 34.51 | 83.8 |
| 1440p Standard | war-council | 614 | 8.39 | 10.86 | 12.38 | 14.55 | 122.7 |
| 1440p Standard | sixth-wagon | 614 | 8.42 | 10.86 | 11.83 | 14.26 | 122.7 |
| 1440p Standard | crown-victory | 611 | 8.34 | 10.72 | 11.59 | 14.30 | 122.2 |
| 1440p Standard | independence | 614 | 8.32 | 10.75 | 11.67 | 13.68 | 122.7 |
| 2160p Standard | approach | 1307 | 9.04 | 11.38 | 13.44 | 15.54 | 108.9 |
| 2160p Standard | lieutenant | 660 | 18.24 | 20.94 | 23.63 | 30.08 | 55.0 |
| 2160p Standard | hold | 1457 | 8.31 | 10.75 | 12.16 | 13.62 | 121.4 |
| 2160p Standard | withdrawal | 1120 | 10.41 | 14.42 | 15.83 | 16.99 | 93.3 |
| 1440p Standard | mill-road | 1492 | 3.33 | 3.99 | 4.38 | 5.14 | 298.3 |
| 1440p Standard | mill-approach | 880 | 5.65 | 6.44 | 7.00 | 8.39 | 176.0 |
| 1440p Standard | mill-square | 533 | 8.70 | 17.61 | 19.01 | 24.24 | 106.5 |
| 1440p Standard | return-account | 1274 | 3.07 | 7.74 | 9.64 | 13.29 | 254.6 |

Test with Tools/Release/Measure-Village.ps1, as described in the [Windows project guide](../production/Revolutionary/README.md). Use -Journey Mill, War or Stand. Add -Ultra for the enhanced preset. Source input SHA-256 is `043cc7491658856963b2290c344887de52c424645cedbc5abca5031247501d28`.

### Repeat and variation

The same 1440p road segment measured 5.34 FPS at first and 298.32 FPS on repeat. During the first launch whole-adapter use peaked at 31,757 MiB of 32,607 MiB. It fell below 27,000 MiB during that run. No separate program was stopped to improve this score. Those counters cover all graphics workloads, so they cannot identify the cause of a particular frame. Both measurements are included.

The 1440p crossing run averaged 111.7 FPS. Its lieutenant view reached 24.36 ms at p99. The 4K Ultra Mill Road run averaged 164.2 FPS in its four sampled views with 24 members, including a held ledger. Only 19 of 32 windows met the 16.67 ms p99 target across 29,253 measured intervals. These measurements do not establish steady 60 FPS in the whole game or performance with 100 rendered people or a major battle. Recheck with a consistent system load and profile the slowest live encounters before increasing crowd counts.

## Unreal 0.17 · The Sixth Wagon

Windows 11, Unreal Engine 5.9 Development, D3D12, Ryzen 9 9950X3D2 and GeForce RTX 5090. Offscreen, uncapped, with audio disabled and one game process at a time with an isolated profile. Each game requested 100% screen percentage at 3840 × 2160 or 2560 × 1440. Dynamic resolution and motion blur were off. Ultra adds five directional shadow cascades, contact shadows and higher quality groups. The runs checked the Ultra shadow preset, shadow resolution and screen percentage in the engine. The War Council holds the local clock. The camera follows the live simulation outdoors.

War Council measures the open book, an outbound consignment and two endings played from the same saved decision. These four views use a held village clock and 18 people in the company. The decision sequence runs between captures and is excluded from its frame intervals. Crossing measures a live approach, the officer view, a stand on the bridge and the withdrawal. Oath tracks a householder through service, movement and restoration. Warmup, launch and PNG writing are excluded.

| Output | Scenario | Seconds | FPS | Views with p95 ≤16.67 ms | p99 ≤16.67 ms | Worst ms | Peak game MiB | Adapter MiB | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4K Ultra | War Council | 20.0 | 75.9 | 0/4 | 0/4 | 25.18 | 1,262 | 7,386–9,073 | 48–99% |
| 4K Ultra | Crossing | 48.1 | 50.0 | 0/4 | 0/4 | 124.27 | 1,272 | 7,402–31,686 | 55–100% |
| 4K Ultra | Oath | 20.0 | 56.4 | 0/4 | 0/4 | 305.55 | 2,352 | 30,351–31,721 | 98–100% |
| 1440p Standard | War Council | 20.0 | 72.4 | 0/4 | 0/4 | 32.53 | 1,153 | 30,110–31,395 | 86–99% |
| 1440p Standard | Crossing | 48.0 | 79.9 | 0/4 | 0/4 | 89.30 | 1,207 | 30,380–31,473 | 98–99% |
| 1440p Standard | Oath | 20.0 | 91.1 | 0/4 | 0/4 | 31.61 | 1,187 | 30,445–31,530 | 99–99% |
| 4K Standard | Crossing | 48.1 | 61.4 | 0/4 | 0/4 | 40.01 | 2,057 | 30,317–31,577 | 98–99% |

FPS uses all sampled frame intervals divided by their total duration. Each p95 and p99 column counts views that met the threshold independently. Whole-adapter observations include other software on the PC. Peak game RAM is the process working set. Frame intervals include CPU scheduling and GPU contention. Runs across presets occurred at different times under shared load. The entire adapter was already using about 30,110 MiB at the first 1440p Council sample and reached over 31,000 MiB on a 32,607 MiB device. Busy samples repeatedly reached 98–99%. The first 4K Council run began nearer 7,550 MiB. These were shared-load measurements. The values cannot establish the game’s own video memory demand or isolate the performance cost of one setting. Repeat when the other workloads have finished before using these intervals for a stable frame budget.

### What the numbers cover

The target was a p99 at or below 16.67 ms. None of the 28 view windows met it. After the final game process exited and the graphics lease was released, a separate adapter sample still reported 30,090 MiB in use and 98% GPU activity. The 1440p runs delivered the best average under this load and still showed long frame intervals. The 4K service register had the longest stall. Recheck with a less busy adapter before treating either resolution as stable.

**4K Ultra** averaged 57.4 FPS across 5,055 frames over 88.1 seconds. The highest per-view p99 was 247.12 ms in enlisted. The slowest frame took 305.55 ms in enlisted.

**1440p Standard** averaged 80.8 FPS across 7,114 frames over 88.1 seconds. The highest per-view p99 was 30.03 ms in lieutenant. The slowest frame took 89.30 ms in withdrawal.

**4K Standard** averaged 61.4 FPS across 2,949 frames over 48.1 seconds in the four crossing views only. The highest per-view p99 was 35.02 ms in lieutenant. The slowest frame took 40.01 ms in withdrawal.

These are short, scripted windows on one PC. The village starts with a 24-member company. The crossing scenario has 25 in the company after recruitment. The crossing exercises officer control and a small group encounter with abstract resolution. These samples do not predict large battles, a full campaign, cold loading or on-screen presentation latency.

### Per-view intervals

| Output | View | Frames | Median ms | p95 ms | p99 ms | Worst ms | FPS |
|---|---|---:|---:|---:|---:|---:|---:|
| 2160p Ultra | war-council | 376 | 12.92 | 18.34 | 20.75 | 24.11 | 75.0 |
| 2160p Ultra | sixth-wagon | 379 | 12.83 | 17.85 | 19.50 | 25.18 | 75.7 |
| 2160p Ultra | crown-victory | 380 | 12.85 | 17.81 | 19.89 | 22.54 | 75.9 |
| 2160p Ultra | independence | 386 | 12.80 | 16.97 | 18.37 | 20.39 | 77.1 |
| 2160p Ultra | approach | 995 | 11.80 | 16.89 | 20.42 | 22.66 | 82.8 |
| 2160p Ultra | lieutenant | 623 | 17.91 | 30.41 | 36.06 | 38.72 | 51.8 |
| 2160p Ultra | hold | 435 | 12.66 | 75.24 | 93.81 | 124.27 | 36.2 |
| 2160p Ultra | withdrawal | 351 | 17.24 | 91.53 | 109.81 | 121.25 | 29.2 |
| 2160p Ultra | enlisted | 209 | 19.87 | 33.67 | 247.12 | 305.55 | 41.8 |
| 2160p Ultra | rank-and-file | 334 | 14.10 | 24.08 | 27.16 | 28.66 | 66.6 |
| 2160p Ultra | march-east | 252 | 18.76 | 30.19 | 35.20 | 37.67 | 50.3 |
| 2160p Ultra | brook-column | 335 | 14.35 | 24.17 | 27.76 | 33.63 | 66.8 |
| 1440p Standard | war-council | 382 | 13.16 | 22.26 | 24.91 | 28.07 | 76.3 |
| 1440p Standard | sixth-wagon | 359 | 13.18 | 23.80 | 26.90 | 31.53 | 71.7 |
| 1440p Standard | crown-victory | 362 | 13.45 | 23.66 | 26.25 | 32.53 | 72.3 |
| 1440p Standard | independence | 347 | 13.98 | 23.79 | 26.18 | 31.11 | 69.4 |
| 1440p Standard | approach | 1092 | 11.03 | 21.25 | 24.09 | 26.47 | 90.9 |
| 1440p Standard | lieutenant | 717 | 15.91 | 26.14 | 30.03 | 34.80 | 59.7 |
| 1440p Standard | hold | 1178 | 10.21 | 20.72 | 23.59 | 28.91 | 98.1 |
| 1440p Standard | withdrawal | 852 | 13.51 | 23.30 | 27.03 | 89.30 | 70.9 |
| 1440p Standard | enlisted | 381 | 13.00 | 20.21 | 28.11 | 31.61 | 76.1 |
| 1440p Standard | rank-and-file | 561 | 8.87 | 18.15 | 22.27 | 23.95 | 112.0 |
| 1440p Standard | march-east | 378 | 13.28 | 21.51 | 24.50 | 24.76 | 75.4 |
| 1440p Standard | brook-column | 505 | 9.93 | 18.94 | 22.27 | 23.63 | 100.9 |
| 2160p Standard | approach | 818 | 14.15 | 24.06 | 27.91 | 34.64 | 68.2 |
| 2160p Standard | lieutenant | 576 | 20.51 | 31.55 | 35.02 | 38.99 | 47.9 |
| 2160p Standard | hold | 883 | 13.39 | 22.93 | 26.15 | 40.00 | 73.5 |
| 2160p Standard | withdrawal | 672 | 16.33 | 28.27 | 33.88 | 40.01 | 55.9 |

Test with Tools/Release/Measure-Village.ps1, as described in the [Windows project guide](../production/Revolutionary/README.md). Use -Journey War, Oath or Stand. Add -Ultra for the enhanced preset. Source input SHA-256 is `89ef1e116ae7778e8b692dd14bc5a221ce5e4ac44ef53424d972b3f9573ed1c8`.

## Unreal 0.16 · Faces in the Ranks

Windows 11, Unreal Engine 5.9 Development, D3D12, Ryzen 9 9950X3D2 and GeForce RTX 5090. Offscreen, uncapped, with audio disabled and one game process at a time with an isolated profile. Each game requested 100% screen percentage at 3840 × 2160 or 2560 × 1440. Dynamic resolution and motion blur were off. Ultra adds five directional shadow cascades, contact shadows and higher quality groups. The runs checked the Ultra shadow preset, shadow resolution and screen percentage in the engine. The family book and Work Book hold the clock. The camera follows the live simulation outdoors.

Oath begins with Enoch Pike's entry on the company roll. The camera follows his character on level ground, during a live crossing order and after an in-memory round trip through the chapter save. Portrait follows Enoch at the farm, Reuben Fiske covering his work and the family service history. Sawyer measures the Work Book and three working shifts at the new timber yard. The two household scripts advance long trips between windows. Outdoor work captures wait for the working pose. Crossing measures the moving column, first-person command and the retreat of the opposing group. Warmup, skipped portions, launch and PNG writing are excluded.

| Output | Scenario | Seconds | FPS | Views with p95 ≤16.67 ms | p99 ≤16.67 ms | Worst ms | Peak game MiB | Adapter MiB | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4K Ultra | Oath | 20.0 | 175.1 | 4/4 | 4/4 | 19.23 | 1,365 | 4,209–9,369 | 34–99% |
| 4K Ultra | Portrait | 21.2 | 193.0 | 4/4 | 4/4 | 7.25 | 1,295 | 2,701–4,207 | 1–99% |
| 4K Ultra | Sawyer | 21.8 | 130.4 | 4/4 | 4/4 | 16.14 | 1,280 | 2,701–9,652 | 1–99% |
| 4K Ultra | Crossing | 48.0 | 106.0 | 3/4 | 1/4 | 30.87 | 1,251 | 7,666–9,481 | 39–99% |
| 1440p Standard | Oath | 20.0 | 230.0 | 4/4 | 4/4 | 13.96 | 1,216 | 2,786–9,232 | 1–99% |
| 1440p Standard | Portrait | 21.2 | 352.3 | 4/4 | 4/4 | 30.95 | 1,199 | 3,595–9,000 | 41–98% |
| 1440p Standard | Sawyer | 21.8 | 204.8 | 4/4 | 4/4 | 14.84 | 1,203 | 3,018–8,987 | 4–99% |
| 1440p Standard | Crossing | 48.0 | 228.8 | 4/4 | 4/4 | 33.78 | 1,182 | 3,654–8,723 | 2–98% |
| 4K Standard | Oath | 20.0 | 214.5 | 4/4 | 4/4 | 15.30 | 1,263 | 3,795–9,033 | 2–99% |

FPS uses all sampled frame intervals divided by their total duration. Each p95 and p99 column counts views that met the threshold independently. Whole-adapter observations include other software on the PC. Peak game RAM is the process working set. Frame intervals include CPU scheduling and GPU contention. Runs across presets occurred at different times under shared load. A difference between two runs cannot be attributed to one setting alone.

### What the numbers cover

**4K Ultra** averaged 139.9 FPS across 15,528 frames over 111.0 seconds. The highest per-view p99 was 19.16 ms in withdrawal. The slowest frame took 30.87 ms in lieutenant. Individual frames went over 16.67 ms in enlisted, approach, lieutenant, withdrawal. The p99 missed 60 FPS in approach, lieutenant, withdrawal.

**1440p Standard** averaged 247.9 FPS across 27,513 frames over 111.0 seconds. The highest per-view p99 was 12.33 ms in lieutenant. The slowest frame took 33.78 ms in withdrawal. Individual frames went over 16.67 ms in family-history, withdrawal.

**4K Standard** averaged 214.5 FPS across 4,293 frames over 20.0 seconds in the four Oath views only. The highest per-view p99 was 13.73 ms in enlisted. The slowest frame took 15.30 ms in enlisted.

These are short, scripted windows on one PC. The village starts with a 24-member company. The crossing scenario has 25 in the company after recruitment. The crossing exercises officer control and a small group encounter with abstract resolution. These samples do not predict large battles, a full campaign, cold loading or on-screen presentation latency.

### Per-view intervals

| Output | View | Frames | Median ms | p95 ms | p99 ms | Worst ms | FPS |
|---|---|---:|---:|---:|---:|---:|---:|
| 2160p Ultra | enlisted | 542 | 7.64 | 14.31 | 15.98 | 19.23 | 108.2 |
| 2160p Ultra | rank-and-file | 1084 | 4.60 | 5.26 | 5.56 | 5.79 | 216.7 |
| 2160p Ultra | march-east | 834 | 6.01 | 6.69 | 6.98 | 7.62 | 166.6 |
| 2160p Ultra | brook-column | 1046 | 4.77 | 5.36 | 5.70 | 6.02 | 209.0 |
| 2160p Ultra | enoch | 1241 | 4.92 | 5.49 | 5.66 | 5.82 | 202.4 |
| 2160p Ultra | beside-the-furrows | 842 | 5.98 | 6.53 | 6.76 | 7.25 | 166.8 |
| 2160p Ultra | taking-over | 977 | 5.10 | 5.65 | 5.95 | 6.30 | 195.4 |
| 2160p Ultra | family-history | 1029 | 4.85 | 5.39 | 5.60 | 6.03 | 205.6 |
| 2160p Ultra | yard-register | 706 | 6.63 | 10.76 | 13.30 | 14.67 | 141.1 |
| 2160p Ultra | first-boards | 681 | 7.76 | 11.17 | 12.10 | 13.05 | 128.6 |
| 2160p Ultra | relief-hand | 773 | 5.78 | 12.74 | 14.31 | 15.94 | 136.9 |
| 2160p Ultra | back-on-shift | 682 | 9.05 | 12.62 | 14.17 | 16.14 | 116.5 |
| 2160p Ultra | approach | 1339 | 8.73 | 14.78 | 16.86 | 19.65 | 111.5 |
| 2160p Ultra | lieutenant | 1124 | 10.95 | 15.25 | 17.56 | 30.87 | 93.6 |
| 2160p Ultra | hold | 1605 | 7.46 | 11.72 | 13.31 | 15.27 | 133.7 |
| 2160p Ultra | withdrawal | 1023 | 11.80 | 16.86 | 19.16 | 26.45 | 85.2 |
| 1440p Standard | enlisted | 845 | 5.59 | 9.29 | 10.77 | 13.26 | 169.0 |
| 1440p Standard | rank-and-file | 1580 | 2.58 | 6.55 | 8.96 | 13.03 | 315.8 |
| 1440p Standard | march-east | 995 | 4.10 | 9.19 | 10.81 | 13.96 | 198.9 |
| 1440p Standard | brook-column | 1182 | 3.25 | 8.32 | 11.34 | 13.77 | 236.2 |
| 1440p Standard | enoch | 1946 | 2.61 | 5.98 | 7.34 | 9.65 | 317.4 |
| 1440p Standard | beside-the-furrows | 1636 | 3.06 | 3.59 | 3.88 | 4.59 | 324.0 |
| 1440p Standard | taking-over | 2028 | 2.43 | 3.13 | 3.55 | 4.25 | 405.5 |
| 1440p Standard | family-history | 1852 | 2.59 | 3.59 | 4.29 | 30.95 | 370.4 |
| 1440p Standard | yard-register | 755 | 7.00 | 9.83 | 11.05 | 13.23 | 150.9 |
| 1440p Standard | first-boards | 1191 | 3.49 | 8.01 | 9.53 | 13.49 | 224.7 |
| 1440p Standard | relief-hand | 1122 | 3.75 | 8.68 | 9.92 | 13.45 | 198.5 |
| 1440p Standard | back-on-shift | 1397 | 3.19 | 7.81 | 9.13 | 14.84 | 239.0 |
| 1440p Standard | approach | 2790 | 3.35 | 7.50 | 8.65 | 14.95 | 232.4 |
| 1440p Standard | lieutenant | 1744 | 5.89 | 10.56 | 12.33 | 16.57 | 145.2 |
| 1440p Standard | hold | 4366 | 2.65 | 3.56 | 5.71 | 8.97 | 363.8 |
| 1440p Standard | withdrawal | 2084 | 5.24 | 8.94 | 10.00 | 33.78 | 173.6 |
| 2160p Standard | enlisted | 746 | 5.61 | 11.83 | 13.73 | 15.30 | 149.1 |
| 2160p Standard | rank-and-file | 1381 | 3.59 | 4.21 | 4.54 | 4.87 | 276.2 |
| 2160p Standard | march-east | 932 | 5.34 | 6.15 | 6.51 | 7.00 | 186.2 |
| 2160p Standard | brook-column | 1234 | 4.03 | 4.67 | 5.00 | 5.76 | 246.7 |

Test with Tools/Release/Measure-Village.ps1, as described in the [Windows project guide](../production/Revolutionary/README.md). Use -Journey Oath, Portrait, Sawyer or Stand. Add -Ultra for the enhanced preset. Source input SHA-256 is `b7fbc5d4fc84748cdaf7eecdfad8c3a313f794f89c49f31d749c7fa8bd2222ee`.

## Unreal 0.15 · The Timber Yard

Windows 11, Unreal Engine 5.9 Development, D3D12, Ryzen 9 9950X3D2 and GeForce RTX 5090. Each run used a single game process and a fresh profile, offscreen with audio disabled and no frame cap. Each game requested 100% screen percentage at 3840 × 2160 or 2560 × 1440. Dynamic resolution and motion blur were off. Ultra adds five directional shadow cascades, contact shadows and higher quality groups. The runs checked the Ultra shadow preset, shadow resolution and screen percentage in the engine. The family book and Work Book hold the clock. The camera follows the live simulation outdoors.

Yard measures a blocked survey, a valid survey, the cart and the foundation. The first two hold the clock. The latter two advance past part of the delivery between windows. Raising follows an uninterrupted build from dispatch to a usable workplace through all four views. Its sample windows include waiting for each phase. Sawyer uses the same household and job rules, with simulation steps between windows to finish long trips. It checks the register, Enoch at work, Reuben covering the job and Enoch back on shift. The last three views wait for an actual working stroke before capture. Crossing runs the small moving encounter in command and officer views. Measurements exclude startup, camera warmup, fast-forwarded sections and PNG writing.

| Output | Scenario | Seconds | FPS | Views with p95 ≤16.67 ms | p99 ≤16.67 ms | Worst ms | Peak game MiB | Adapter MiB | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4K Ultra | Yard | 20.0 | 217.2 | 4/4 | 4/4 | 5.96 | 1,303 | 2,094–3,628 | 1–99% |
| 4K Ultra | Raising | 54.8 | 210.7 | 4/4 | 4/4 | 10.45 | 1,287 | 2,098–3,623 | 1–99% |
| 4K Ultra | Sawyer | 21.8 | 180.6 | 4/4 | 4/4 | 13.07 | 1,290 | 2,098–3,625 | 1–99% |
| 4K Ultra | Crossing | 48.0 | 175.2 | 4/4 | 4/4 | 30.30 | 1,271 | 2,098–3,886 | 1–99% |
| 1440p Standard | Yard | 20.0 | 211.1 | 4/4 | 4/4 | 23.29 | 1,218 | 3,481–10,982 | 96–99% |
| 1440p Standard | Raising | 54.8 | 281.4 | 4/4 | 4/4 | 27.84 | 1,208 | 2,435–8,389 | 1–98% |
| 1440p Standard | Sawyer | 21.8 | 156.2 | 4/4 | 4/4 | 20.23 | 1,184 | 6,959–8,079 | 17–98% |
| 1440p Standard | Crossing | 48.0 | 200.4 | 4/4 | 4/4 | 23.56 | 1,150 | 3,241–8,391 | 32–99% |
| 4K Standard | Sawyer | 21.8 | 172.4 | 4/4 | 4/4 | 16.52 | 1,277 | 2,114–8,259 | 1–99% |

FPS uses all sampled frame intervals divided by their total duration. Each p95 and p99 column counts views that met the threshold independently. Whole-adapter observations include other software on the PC. Peak game RAM is the process working set. Frame intervals include CPU scheduling and GPU contention. Runs across presets occurred at different times under shared load. A difference between two runs cannot be attributed to one setting alone.

### What the numbers cover

All 36 views kept their 99th percentile under the 16.67 ms target across 64,679 measured intervals. Eight views had at least one slower frame. The largest spike occurred during the 4K withdrawal, at 30.305 ms. The adapter peaked at 3,886 MiB during the Ultra runs and 10,982 MiB during the later 1440p runs. This difference in shared load matters when comparing presets.

**4K Ultra** averaged 195.3 FPS across 28,243 frames over 144.6 seconds. The highest per-view p99 was 7.67 ms in withdrawal. The slowest frame took 30.30 ms in withdrawal. Individual frames went over 16.67 ms in hold and withdrawal.

**1440p Standard** averaged 225.9 FPS across 32,677 frames over 144.6 seconds. The highest per-view p99 was 13.21 ms in yard-register. The slowest frame took 27.84 ms in last-turn. Individual frames went over 16.67 ms in stone-feet, last-turn, sleepers, yard-register, approach, lieutenant.

**4K Standard** averaged 172.4 FPS across 3,759 frames over 21.8 seconds in the four Sawyer views only. The highest per-view p99 was 13.28 ms in back-on-shift. The slowest frame took 16.52 ms in back-on-shift.

These are short, scripted windows on one PC. The village starts with a 24-member company. The crossing scenario has 25 in the company after recruitment. The crossing exercises officer control and a small group encounter with abstract resolution. These samples do not predict large battles, a full campaign, cold loading or on-screen presentation latency.

### Per-view intervals

| Output | View | Frames | Median ms | p95 ms | p99 ms | Worst ms | FPS |
|---|---|---:|---:|---:|---:|---:|---:|
| 2160p Ultra | held-ground | 1087 | 4.57 | 5.24 | 5.47 | 5.78 | 217.2 |
| 2160p Ultra | timber-survey | 1048 | 4.77 | 5.25 | 5.55 | 5.75 | 209.4 |
| 2160p Ultra | from-stores | 1132 | 4.41 | 4.96 | 5.25 | 5.64 | 226.2 |
| 2160p Ultra | stone-feet | 1079 | 4.61 | 5.28 | 5.66 | 5.96 | 215.7 |
| 2160p Ultra | last-turn | 5700 | 4.59 | 5.18 | 5.43 | 6.37 | 217.1 |
| 2160p Ultra | sleepers | 1446 | 4.71 | 5.41 | 5.75 | 6.16 | 211.3 |
| 2160p Ultra | raising-bents | 2839 | 4.87 | 5.49 | 5.82 | 6.89 | 205.0 |
| 2160p Ultra | timber-shed | 1562 | 5.02 | 5.59 | 5.93 | 10.45 | 198.8 |
| 2160p Ultra | yard-register | 773 | 6.46 | 7.00 | 7.22 | 7.39 | 154.5 |
| 2160p Ultra | first-boards | 1000 | 5.26 | 5.97 | 6.27 | 6.63 | 188.7 |
| 2160p Ultra | relief-hand | 1039 | 5.41 | 6.09 | 6.31 | 6.68 | 184.0 |
| 2160p Ultra | back-on-shift | 1126 | 5.18 | 5.79 | 6.08 | 13.07 | 192.5 |
| 2160p Ultra | approach | 2136 | 5.61 | 6.23 | 6.54 | 7.26 | 177.9 |
| 2160p Ultra | lieutenant | 1922 | 6.22 | 6.89 | 7.27 | 7.69 | 160.1 |
| 2160p Ultra | hold | 2525 | 4.72 | 5.35 | 5.66 | 19.29 | 210.4 |
| 2160p Ultra | withdrawal | 1829 | 6.54 | 7.20 | 7.67 | 30.30 | 152.3 |
| 1440p Standard | held-ground | 1117 | 3.96 | 7.46 | 8.22 | 8.61 | 223.3 |
| 1440p Standard | timber-survey | 1184 | 3.38 | 8.00 | 9.63 | 11.19 | 236.6 |
| 1440p Standard | from-stores | 987 | 4.68 | 8.43 | 10.14 | 15.26 | 197.2 |
| 1440p Standard | stone-feet | 937 | 4.78 | 8.84 | 11.63 | 23.29 | 187.3 |
| 1440p Standard | last-turn | 7494 | 2.75 | 6.82 | 8.14 | 27.84 | 285.3 |
| 1440p Standard | sleepers | 1416 | 4.58 | 7.44 | 9.60 | 19.45 | 206.8 |
| 1440p Standard | raising-bents | 4444 | 2.48 | 6.76 | 8.34 | 11.86 | 320.9 |
| 1440p Standard | timber-shed | 2069 | 3.18 | 7.02 | 7.97 | 9.47 | 263.4 |
| 1440p Standard | yard-register | 686 | 7.49 | 10.52 | 13.21 | 20.23 | 137.1 |
| 1440p Standard | first-boards | 913 | 5.50 | 9.46 | 11.80 | 13.17 | 172.3 |
| 1440p Standard | relief-hand | 818 | 6.91 | 9.88 | 10.83 | 13.38 | 144.9 |
| 1440p Standard | back-on-shift | 988 | 5.75 | 8.73 | 10.70 | 12.81 | 169.0 |
| 1440p Standard | approach | 2118 | 5.37 | 8.55 | 10.08 | 19.47 | 176.4 |
| 1440p Standard | lieutenant | 2068 | 4.99 | 9.38 | 10.05 | 23.56 | 172.2 |
| 1440p Standard | hold | 3572 | 2.59 | 6.89 | 9.08 | 15.10 | 297.6 |
| 1440p Standard | withdrawal | 1866 | 6.49 | 9.96 | 10.90 | 14.19 | 155.5 |
| 2160p Standard | yard-register | 946 | 5.27 | 5.84 | 6.11 | 6.30 | 189.2 |
| 2160p Standard | first-boards | 1142 | 4.30 | 7.48 | 9.49 | 10.97 | 215.3 |
| 2160p Standard | relief-hand | 830 | 6.75 | 9.91 | 10.36 | 10.79 | 146.9 |
| 2160p Standard | back-on-shift | 841 | 6.92 | 11.00 | 13.28 | 16.52 | 143.7 |

Test with Tools/Release/Measure-Village.ps1, as described in the [Windows project guide](../production/Revolutionary/README.md). Use -Journey Yard, Raising, Sawyer or Stand. Add -Ultra for the enhanced preset. Source input SHA-256 is `d26eccd6b3745ae7df390879a6621fe8a42026901bacaf516f544c8d766855e9`.

## Unreal 0.14 · A Call Home

Windows 11, Unreal Engine 5.9 Development, D3D12, Ryzen 9 9950X3D2 and GeForce RTX 5090. Offscreen, uncapped, one game process at a time with an isolated profile. Each game requested 100% screen percentage at 3840 × 2160 or 2560 × 1440. Dynamic resolution and motion blur were off. Ultra adds five directional shadow cascades, contact shadows and higher quality groups. The runs checked the Ultra shadow preset, shadow resolution and screen percentage in the engine. The family book and Work Book hold the clock. The camera follows the live simulation outdoors.

Trades follows Enoch Pike from a paused ledger to three live workplaces. The harness advances the remaining walk in the same simulation and checks the final tick against a saved copy before framing the worker. Each active sample includes real animated work, with a short wait for a stroke before taking the picture. Call includes the request, the walk home, the substitute at work and the recorded decision. Portrait shows the requester from two angles, the substitute at the same plot and the family history. Both use simulation steps outside the measured windows to advance through long trips and the home interval. Crossing follows a moving encounter through command and officer views. All scenarios use four views per process. Measurements exclude startup, camera warmup, fast-forwarded portions of the journeys and PNG writing.

| Output | Scenario | Seconds | FPS | Views with p95 ≤16.67 ms | p99 ≤16.67 ms | Worst ms | Peak game MiB | Adapter MiB | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4K Ultra | Trades | 23.1 | 146.3 | 4/4 | 4/4 | 23.46 | 1,275 | 3,525–8,507 | 1–99% |
| 4K Ultra | Portrait | 21.2 | 141.9 | 4/4 | 4/4 | 20.07 | 1,242 | 6,989–8,506 | 1–99% |
| 4K Ultra | Crossing | 48.0 | 164.1 | 4/4 | 4/4 | 16.93 | 1,246 | 3,458–8,787 | 35–99% |
| 4K Ultra | Call | 20.9 | 120.3 | 4/4 | 3/4 | 40.74 | 1,265 | 5,301–8,723 | 1–99% |
| 4K Standard | Trades | 23.1 | 201.2 | 4/4 | 4/4 | 18.01 | 1,264 | 2,011–3,373 | 1–99% |
| 1440p Standard | Trades | 23.0 | 194.8 | 4/4 | 4/4 | 19.25 | 1,163 | 6,547–8,706 | 35–98% |
| 1440p Standard | Portrait | 21.2 | 382.3 | 4/4 | 4/4 | 15.06 | 1,165 | 2,011–3,355 | 1–98% |
| 1440p Standard | Crossing | 48.0 | 240.7 | 4/4 | 4/4 | 22.47 | 1,152 | 3,104–8,143 | 1–98% |
| 1440p Standard | Call | 20.8 | 229.6 | 4/4 | 4/4 | 15.72 | 1,169 | 2,088–8,433 | 1–98% |

FPS uses all sampled frame intervals divided by their total duration. Each p95 and p99 column counts views that met the threshold independently. Whole-adapter observations include other software on the PC. Peak game RAM is the process working set. Frame intervals include CPU scheduling and GPU contention. Runs across presets occurred at different times under shared load. A difference between two runs cannot be attributed to one setting alone.

### The 60 FPS target

The nine test runs recorded 50,332 intervals. The first two percentile columns count views that stayed inside the 16.67 ms budget at that percentile. The last column counts views with at least one frame over budget.

| Preset | Intervals | Overall FPS | p95 in budget | p99 in budget | Any frame over |
|---|---:|---:|---:|---:|---:|
| 4K Ultra | 16,766 | 148.2 | 16/16 | 15/16 | 8/16 |
| 4K Standard | 4,639 | 201.2 | 4/4 | 4/4 | 1/4 |
| 1440p Standard | 28,927 | 255.8 | 16/16 | 16/16 | 3/16 |

All 16 views at 1440p met the target at p99. The worst single interval was 22.47 ms in the officer view at this resolution. At Ultra 4K, the substitute at work reached 16.982 ms at p99. The longest individual interval was 40.744 ms on the return screen. Standard 4K covers the four work views only.

### Separate trace of the crossing

The earlier 207 ms withdrawal hitch did not recur in these runs. An additional 1440p Standard crossing with frame, CPU, GPU and bookmark tracing captured 14,704 intervals. The four p99 values in scene order were 3.588, 6.620, 3.381 and 4.703 ms. One hold interval lasted 51.964 ms. This trace is excluded from the tables.

Unreal Insights exported 45,894 timing events from 33.530 to 33.630 seconds. The 52.401 ms engine tick at 33.5615 s includes 44.159 ms in the game thread's WaitForTasks. The render thread spent about 48.45 ms waiting for visibility tasks at the same time. These waits overlap. No recorded CPU scope boundary appears between 33.566 and 33.605 s. The neighboring screenshot exports were outside this interval. The trace identifies the stall but cannot establish its cause. The next profiling pass should include operating system scheduling and a longer interactive run.

Short offscreen tests cover the current village and small encounter. A sustained frame rate in a crowded, traversable campaign remains unproven.

### Per-view intervals

| Output | View | Frames | Median ms | p95 ms | p99 ms | Worst ms | FPS |
|---|---|---:|---:|---:|---:|---:|---:|
| 2160p Ultra | on-the-road | 550 | 7.19 | 14.85 | 16.66 | 23.46 | 109.8 |
| 2160p Ultra | furrows | 1137 | 6.04 | 8.81 | 13.18 | 18.21 | 157.9 |
| 2160p Ultra | shavings | 1001 | 5.82 | 6.69 | 7.25 | 8.58 | 171.2 |
| 2160p Ultra | at-the-bench | 684 | 6.25 | 12.38 | 13.92 | 19.59 | 136.8 |
| 2160p Ultra | enoch | 932 | 5.10 | 11.71 | 14.20 | 20.07 | 151.7 |
| 2160p Ultra | beside-the-furrows | 609 | 6.29 | 14.31 | 16.59 | 19.60 | 120.6 |
| 2160p Ultra | taking-over | 714 | 5.51 | 12.10 | 14.16 | 15.23 | 142.6 |
| 2160p Ultra | family-history | 753 | 5.51 | 10.96 | 12.94 | 14.93 | 150.5 |
| 2160p Ultra | approach | 1603 | 5.90 | 13.36 | 15.43 | 16.93 | 133.6 |
| 2160p Ultra | lieutenant | 1929 | 6.20 | 6.87 | 7.20 | 14.18 | 160.7 |
| 2160p Ultra | hold | 2522 | 4.73 | 5.36 | 5.71 | 6.90 | 210.1 |
| 2160p Ultra | withdrawal | 1823 | 6.56 | 7.62 | 8.60 | 12.59 | 151.9 |
| 2160p Ultra | a-call-home | 470 | 10.84 | 13.67 | 15.27 | 16.61 | 94.0 |
| 2160p Ultra | homeward | 716 | 5.95 | 12.56 | 15.23 | 16.47 | 143.0 |
| 2160p Ultra | cover-shift | 689 | 6.48 | 15.01 | 16.98 | 23.13 | 118.0 |
| 2160p Ultra | home-again | 634 | 6.14 | 12.97 | 15.53 | 40.74 | 126.7 |
| 2160p Standard | on-the-road | 942 | 5.27 | 5.98 | 6.43 | 10.78 | 188.2 |
| 2160p Standard | furrows | 1523 | 4.68 | 5.35 | 5.74 | 18.01 | 211.5 |
| 2160p Standard | shavings | 1194 | 4.89 | 5.57 | 6.47 | 10.57 | 204.2 |
| 2160p Standard | at-the-bench | 980 | 5.08 | 5.78 | 6.14 | 8.02 | 195.8 |
| 1440p Standard | on-the-road | 841 | 5.47 | 10.20 | 11.01 | 11.64 | 168.1 |
| 1440p Standard | furrows | 1554 | 3.51 | 9.28 | 11.80 | 14.38 | 215.9 |
| 1440p Standard | shavings | 1166 | 3.86 | 9.67 | 11.61 | 19.25 | 199.4 |
| 1440p Standard | at-the-bench | 928 | 4.10 | 10.05 | 12.37 | 14.75 | 185.5 |
| 1440p Standard | enoch | 2423 | 2.50 | 2.98 | 3.32 | 9.41 | 395.9 |
| 1440p Standard | beside-the-furrows | 1655 | 3.02 | 3.65 | 4.11 | 4.96 | 328.0 |
| 1440p Standard | taking-over | 2100 | 2.34 | 2.96 | 3.32 | 4.50 | 419.9 |
| 1440p Standard | family-history | 1916 | 2.51 | 3.38 | 4.09 | 15.06 | 383.1 |
| 1440p Standard | approach | 2964 | 2.99 | 8.15 | 10.06 | 19.42 | 247.0 |
| 1440p Standard | lieutenant | 1881 | 4.78 | 11.88 | 14.13 | 22.47 | 156.7 |
| 1440p Standard | hold | 3530 | 2.63 | 7.21 | 9.81 | 12.93 | 294.2 |
| 1440p Standard | withdrawal | 3181 | 3.74 | 4.33 | 4.61 | 5.85 | 265.1 |
| 1440p Standard | a-call-home | 779 | 6.25 | 9.68 | 10.29 | 10.78 | 155.8 |
| 1440p Standard | homeward | 1392 | 3.07 | 6.80 | 8.12 | 11.24 | 278.1 |
| 1440p Standard | cover-shift | 1175 | 3.73 | 9.67 | 11.48 | 15.72 | 201.1 |
| 1440p Standard | home-again | 1442 | 3.39 | 3.97 | 6.89 | 12.18 | 288.4 |

Test with Tools/Release/Measure-Village.ps1, as described in the [Windows project guide](../production/Revolutionary/README.md). Use -Journey Call, Portrait, Trades or Stand. Add -Ultra for the enhanced preset. Source input SHA-256 is `1f65ce0ba1123a22b241eca8f2ec1602641b0fa0cec9855b977b036423ec37e8`.

## Unreal 0.13 · A Day’s Work

Windows 11, Unreal Engine 5.9 Development, D3D12, Ryzen 9 9950X3D2 and GeForce RTX 5090. Offscreen, uncapped, one game process at a time with an isolated profile. Each game requested 100% screen percentage at 3840 × 2160 or 2560 × 1440. Dynamic resolution and motion blur were off. Ultra adds five directional shadow cascades, contact shadows and higher quality groups. The runs checked the Ultra shadow preset, shadow resolution and screen percentage in the engine. The two household book pages are paused. The close-up and walk use live time.

Trades follows Enoch Pike from a paused ledger to three live workplaces. The harness advances the remaining walk in the same simulation and checks the final tick against a saved copy before framing the worker. Each active sample includes real animated work, with a short wait for a stroke before taking the picture. Residents includes the household, a live walk and an enlistment. Workforce includes the timber yard, a moving wagon, the Work Book and an officer. Crossing follows a moving encounter through command and officer views. All scenarios use four views per process. Measurements exclude startup, camera warmup, the skipped commute and PNG writing.

| Output | Scenario | Seconds | FPS | Views with p95 ≤16.67 ms | p99 ≤16.67 ms | Worst ms | Peak game MiB | Adapter MiB | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4K Ultra | Trades | 23.1 | 116.1 | 3/4 | 3/4 | 23.50 | 1,249 | 3,019–8,152 | 52–99% |
| 4K Ultra | Residents | 20.0 | 162.7 | 4/4 | 4/4 | 16.70 | 1,233 | 3,066–8,182 | 33–99% |
| 4K Ultra | Crossing | 48.0 | 118.8 | 4/4 | 2/4 | 61.52 | 1,234 | 3,073–7,978 | 48–99% |
| 4K Ultra | Workforce | 20.0 | 113.9 | 4/4 | 2/4 | 21.08 | 1,263 | 6,024–8,011 | 30–99% |
| 4K Standard | Trades | 23.0 | 177.0 | 4/4 | 4/4 | 14.08 | 1,256 | 1,955–9,204 | 2–99% |
| 1440p Standard | Trades | 23.0 | 204.5 | 4/4 | 4/4 | 13.43 | 1,184 | 2,658–7,609 | 44–98% |
| 1440p Standard | Residents | 20.0 | 245.9 | 4/4 | 4/4 | 13.96 | 1,188 | 6,329–7,699 | 50–98% |
| 1440p Standard | Crossing | 48.0 | 278.0 | 4/4 | 4/4 | 207.02 | 1,162 | 2,576–7,677 | 16–98% |
| 1440p Standard | Workforce | 20.0 | 210.2 | 4/4 | 4/4 | 13.33 | 1,181 | 2,855–7,385 | 29–98% |

FPS uses all sampled frame intervals divided by their total duration. Each p95 and p99 column counts views that met the threshold independently. Whole-adapter observations include other software on the PC. Peak game RAM is the process working set. Frame intervals include CPU scheduling and GPU contention. Runs across presets occurred at different times under shared load. A difference between two runs cannot be attributed to one setting alone.

Across 45,186 frame intervals in 36 views, all 16 at 1440p Standard, all four at 4K Standard and 11 of 16 at 4K Ultra kept their 99th percentile within 16.67 ms. The baseline had a 207.023 ms frame during the 1440p withdrawal. This matters even with a 4.656 ms 99th percentile in that view.

Two further 1440p crossing runs are reported separately. During withdrawal the uninstrumented repeat reached 15.337 ms at worst and 11.447 ms at the 99th percentile. With a trace enabled, those numbers were 19.391 and 11.090 ms. Across the full four-view sequence the slowest frames were 19.082 and 19.391 ms respectively. Neither run reproduced the original hitch. Its cause remains open. Keep the trace as a comparison for a longer interactive playthrough. Short offscreen runs cannot establish uninterrupted 60 FPS or predict thousands of simultaneous characters.

### Per-view intervals

| Output | View | Frames | Median ms | p95 ms | p99 ms | Worst ms | FPS |
|---|---|---:|---:|---:|---:|---:|---:|
| 2160p Ultra | on-the-road | 410 | 12.04 | 17.00 | 18.63 | 19.44 | 81.9 |
| 2160p Ultra | furrows | 990 | 6.12 | 12.21 | 15.15 | 16.45 | 137.6 |
| 2160p Ultra | shavings | 678 | 8.67 | 11.26 | 12.57 | 23.50 | 115.9 |
| 2160p Ultra | at-the-bench | 599 | 6.46 | 14.37 | 15.99 | 16.90 | 119.7 |
| 2160p Ultra | at-the-door | 749 | 5.29 | 11.42 | 14.17 | 15.71 | 149.6 |
| 2160p Ultra | new-neighbors | 738 | 5.41 | 10.75 | 13.34 | 14.76 | 147.6 |
| 2160p Ultra | first-shift | 892 | 4.70 | 9.50 | 11.18 | 12.38 | 178.4 |
| 2160p Ultra | in-service | 877 | 4.84 | 9.63 | 10.70 | 16.70 | 175.3 |
| 2160p Ultra | approach | 1238 | 9.81 | 14.08 | 16.11 | 61.52 | 103.1 |
| 2160p Ultra | lieutenant | 1223 | 10.21 | 15.04 | 16.90 | 24.86 | 101.9 |
| 2160p Ultra | hold | 1961 | 5.46 | 9.50 | 10.19 | 20.46 | 163.4 |
| 2160p Ultra | withdrawal | 1282 | 7.17 | 16.13 | 17.86 | 20.30 | 106.8 |
| 2160p Ultra | work-book | 551 | 6.90 | 16.41 | 18.03 | 20.15 | 110.1 |
| 2160p Ultra | timber-yard | 660 | 5.79 | 12.90 | 14.58 | 21.08 | 131.9 |
| 2160p Ultra | delivery | 650 | 8.22 | 11.14 | 13.19 | 15.34 | 129.9 |
| 2160p Ultra | officer | 419 | 11.76 | 15.79 | 16.90 | 19.97 | 83.8 |
| 2160p Standard | on-the-road | 970 | 5.12 | 5.68 | 5.92 | 6.25 | 193.9 |
| 2160p Standard | furrows | 1497 | 4.78 | 5.40 | 5.82 | 12.61 | 208.0 |
| 2160p Standard | shavings | 751 | 7.71 | 10.51 | 11.47 | 13.69 | 128.5 |
| 2160p Standard | at-the-bench | 862 | 5.06 | 9.97 | 12.69 | 14.08 | 172.4 |
| 1440p Standard | on-the-road | 1116 | 4.00 | 8.62 | 9.37 | 13.31 | 223.2 |
| 1440p Standard | furrows | 1342 | 4.91 | 8.68 | 9.23 | 11.10 | 186.4 |
| 1440p Standard | shavings | 1188 | 3.76 | 9.10 | 10.66 | 13.43 | 203.2 |
| 1440p Standard | at-the-bench | 1067 | 3.88 | 9.02 | 10.47 | 12.66 | 213.3 |
| 1440p Standard | at-the-door | 1231 | 3.38 | 7.51 | 9.44 | 13.96 | 246.1 |
| 1440p Standard | new-neighbors | 1454 | 2.75 | 6.90 | 8.87 | 11.26 | 290.8 |
| 1440p Standard | first-shift | 1231 | 3.85 | 7.33 | 8.72 | 10.44 | 246.0 |
| 1440p Standard | in-service | 1005 | 4.72 | 7.67 | 9.18 | 13.22 | 200.9 |
| 1440p Standard | approach | 3401 | 2.96 | 7.16 | 8.49 | 23.70 | 283.4 |
| 1440p Standard | lieutenant | 1947 | 5.03 | 9.96 | 11.48 | 14.08 | 162.2 |
| 1440p Standard | hold | 4834 | 2.43 | 2.96 | 4.03 | 9.02 | 402.8 |
| 1440p Standard | withdrawal | 3166 | 3.71 | 4.30 | 4.66 | 207.02 | 263.8 |
| 1440p Standard | work-book | 646 | 7.83 | 10.78 | 12.38 | 13.33 | 129.1 |
| 1440p Standard | timber-yard | 1217 | 3.23 | 8.19 | 9.73 | 12.47 | 243.3 |
| 1440p Standard | delivery | 1565 | 2.57 | 6.91 | 7.75 | 10.74 | 312.8 |
| 1440p Standard | officer | 779 | 5.83 | 9.87 | 10.34 | 10.77 | 155.8 |

Test with Tools/Release/Measure-Village.ps1, as described in the [Windows project guide](../production/Revolutionary/README.md). Use -Journey Trades, Residents or Stand, or -WorkFrames. Add -Ultra for the enhanced preset. Source input SHA-256 is `28ae9944b89ce4bba32fadc737af00b236004ddc96e684b9554563f8f7557e44`.

## Unreal 0.12 · The People Next Door

Windows 11, Unreal Engine 5.9 Development, D3D12, Ryzen 9 9950X3D2 and GeForce RTX 5090. Offscreen, uncapped, one game process at a time with an isolated profile. Each game requested 100% screen percentage at 3840 × 2160 or 2560 × 1440. Dynamic resolution and motion blur were off. Ultra adds five directional shadow cascades, contact shadows and higher quality groups. The runs checked the Ultra shadow preset, shadow resolution and screen percentage in the engine.

Residents follows one adult from the yard to the household register, a live walk and the enlistment result. It uses a constructed opening and holds time on the two book pages. Site selection uses inspection checkpoints. House uses a live construction cycle. Crossing switches between overhead and officer views in a moving defense. Workforce covers the Work Book, a staffed yard, the wagon and officer view. These are four-view tests with a warm-up before each sample. They exclude startup, level creation and PNG writes.

| Output | Scenario | Seconds | FPS | Views with p95 ≤16.67 ms | p99 ≤16.67 ms | Worst ms | Peak game MiB | Adapter MiB | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 4K Ultra | Residents | 20.0 | 222.6 | 4/4 | 4/4 | 24.31 | 1,229 | 2,998–7,807 | 28–99% |
| 4K Standard | Residents | 20.0 | 224.5 | 4/4 | 4/4 | 15.12 | 1,238 | 5,960–7,858 | 1–99% |
| 1440p Standard | Residents | 20.0 | 293.2 | 4/4 | 4/4 | 32.38 | 1,181 | 1,480–10,737 | 1–98% |
| 4K Ultra | Site selection | 20.0 | 210.8 | 4/4 | 4/4 | 29.70 | 1,258 | 2,988–7,742 | 1–99% |
| 4K Ultra | House | 56.7 | 224.5 | 4/4 | 4/4 | 18.30 | 1,246 | 3,015–7,828 | 45–98% |
| 4K Ultra | Crossing | 48.0 | 214.9 | 4/4 | 4/4 | 69.49 | 1,236 | 2,951–7,855 | 28–99% |
| 4K Ultra | Workforce | 20.0 | 193.4 | 4/4 | 4/4 | 19.87 | 1,251 | 3,025–8,137 | 28–99% |
| 1440p Standard | House | 56.7 | 313.5 | 4/4 | 4/4 | 17.04 | 1,172 | 2,381–7,444 | 43–98% |
| 1440p Standard | Crossing | 48.0 | 317.1 | 4/4 | 4/4 | 17.08 | 1,145 | 1,497–7,517 | 0–98% |
| 1440p Standard | Workforce | 20.0 | 312.0 | 4/4 | 4/4 | 12.82 | 1,180 | 5,946–7,349 | 28–98% |

FPS uses all sampled frame intervals divided by their total duration. Each p95 and p99 column counts views that met the threshold independently. Whole-adapter observations include other software on the PC. Peak game RAM is the process working set. Frame intervals include CPU scheduling and GPU contention. Runs across presets occurred at different times under shared load. A difference between two runs cannot be attributed to one setting alone.

All 40 views, including all 16 at 1440p, had p99 below 16.67 ms. The longest measured interval was 69.49 ms during the 4K Ultra withdrawal. The 1440p walk had one 32.38 ms maximum. Inspect these transitions in a trace before scaling up. The average excludes startup. Averages across these 85,218 intervals describe one village and a small crossing. Large forces, long journeys, live input latency and frame delivery to a physical monitor remain untested here.

The two 4K household sequences averaged 222.6 FPS on Ultra and 224.5 FPS on Standard. The added shadows are practical for this chapter on the tested PC. Different background workloads and the short samples limit comparisons. At 1440p, the four scenario averages ranged from 293.2 to 317.1 FPS. The highest observed game working set in the ten tests was about 1,258 MiB.

### Per-view intervals

| Output | View | Frames | Median ms | p95 ms | p99 ms | Worst ms | FPS |
|---|---|---:|---:|---:|---:|---:|---:|
| 2160p Ultra | at-the-door | 1445 | 3.16 | 5.65 | 9.19 | 24.31 | 288.9 |
| 2160p Ultra | new-neighbors | 1147 | 3.60 | 8.04 | 8.59 | 12.81 | 229.1 |
| 2160p Ultra | first-shift | 1102 | 3.90 | 7.63 | 8.50 | 9.09 | 220.3 |
| 2160p Ultra | in-service | 762 | 6.56 | 9.57 | 10.36 | 12.28 | 152.2 |
| 2160p Standard | at-the-door | 1097 | 4.34 | 7.78 | 9.37 | 15.12 | 219.2 |
| 2160p Standard | new-neighbors | 918 | 5.21 | 8.16 | 10.01 | 15.02 | 183.5 |
| 2160p Standard | first-shift | 1370 | 2.87 | 7.02 | 7.88 | 9.46 | 273.9 |
| 2160p Standard | in-service | 1108 | 4.54 | 7.41 | 8.88 | 10.20 | 221.6 |
| 1440p Standard | at-the-door | 1704 | 2.26 | 6.59 | 7.12 | 8.06 | 340.6 |
| 1440p Standard | new-neighbors | 1278 | 3.90 | 6.71 | 8.39 | 10.06 | 255.2 |
| 1440p Standard | first-shift | 980 | 5.05 | 7.17 | 8.85 | 32.38 | 195.9 |
| 1440p Standard | in-service | 1907 | 2.04 | 6.08 | 8.07 | 10.76 | 381.3 |
| 2160p Ultra | blocked-plot | 1008 | 4.55 | 7.75 | 8.32 | 8.70 | 201.4 |
| 2160p Ultra | home-site | 1114 | 3.51 | 8.25 | 11.51 | 29.70 | 222.8 |
| 2160p Ultra | builder-cart | 1122 | 3.38 | 8.18 | 9.27 | 11.48 | 224.2 |
| 2160p Ultra | footing | 974 | 5.01 | 8.62 | 9.81 | 12.99 | 194.7 |
| 2160p Ultra | timber-run | 4174 | 3.32 | 8.11 | 9.65 | 13.59 | 229.4 |
| 2160p Ultra | foundation | 3121 | 3.23 | 7.80 | 9.92 | 15.09 | 243.0 |
| 2160p Ultra | raising | 3141 | 3.68 | 7.90 | 8.80 | 18.30 | 226.8 |
| 2160p Ultra | new-home | 2304 | 4.02 | 9.27 | 10.60 | 16.17 | 194.4 |
| 2160p Ultra | approach | 2761 | 3.64 | 8.02 | 8.90 | 13.35 | 230.0 |
| 2160p Ultra | lieutenant | 2453 | 3.84 | 8.66 | 10.24 | 13.02 | 204.4 |
| 2160p Ultra | hold | 2694 | 3.76 | 7.83 | 8.69 | 12.68 | 224.4 |
| 2160p Ultra | withdrawal | 2412 | 3.72 | 9.18 | 11.62 | 69.49 | 201.0 |
| 2160p Ultra | work-book | 719 | 7.14 | 10.92 | 13.28 | 15.41 | 143.7 |
| 2160p Ultra | timber-yard | 766 | 6.38 | 9.34 | 10.69 | 12.64 | 153.0 |
| 2160p Ultra | delivery | 1132 | 3.33 | 8.29 | 10.10 | 12.85 | 226.2 |
| 2160p Ultra | officer | 1254 | 3.62 | 7.83 | 9.64 | 19.87 | 250.6 |
| 1440p Standard | timber-run | 5722 | 2.43 | 6.20 | 8.32 | 11.13 | 314.8 |
| 1440p Standard | foundation | 3357 | 3.65 | 6.59 | 8.43 | 10.88 | 261.3 |
| 1440p Standard | raising | 4774 | 2.32 | 6.22 | 7.76 | 11.98 | 344.7 |
| 1440p Standard | new-home | 3929 | 2.39 | 6.12 | 7.25 | 17.04 | 331.7 |
| 1440p Standard | approach | 4051 | 2.33 | 5.86 | 6.74 | 12.17 | 337.5 |
| 1440p Standard | lieutenant | 2845 | 4.18 | 7.16 | 8.88 | 17.08 | 237.0 |
| 1440p Standard | hold | 4533 | 2.18 | 5.97 | 7.26 | 9.95 | 377.7 |
| 1440p Standard | withdrawal | 3796 | 2.50 | 6.28 | 7.37 | 9.38 | 316.3 |
| 1440p Standard | work-book | 1258 | 2.96 | 7.55 | 9.26 | 12.00 | 251.4 |
| 1440p Standard | timber-yard | 1845 | 2.09 | 5.84 | 7.73 | 12.00 | 368.9 |
| 1440p Standard | delivery | 1818 | 2.06 | 5.88 | 7.39 | 9.91 | 363.5 |
| 1440p Standard | officer | 1323 | 2.86 | 7.09 | 8.49 | 12.82 | 264.5 |

Test with Tools/Release/Measure-Village.ps1, as described in the [Windows project guide](../production/Revolutionary/README.md). Use -Journey Residents, House, Site or Stand, or -WorkFrames. Add -Ultra for the enhanced preset. Source input SHA-256 is `0173a937420b86831f31c90cdf7dcc62fa1c246a94a481829b91c0ebea0bf8ac`.

## Unreal 0.11 · A House on the Brook

The Windows Development game ran on an RTX 5090 with D3D12 and a fixed 100% screen percentage. The launchers use identical quality settings at both resolutions. There is no dynamic resolution in these captures. The renderer ran offscreen. Each sequence started a separate process and profile. Only one game benchmark ran at a time. Other processes shared the PC and graphics card. A separate CPU-rendered browser check of the field guide ran during the 1440p construction sequence.

House follows a live delivery and construction through move-in. Stand covers a single moving crossing encounter with an officer handoff. Site uses controlled checkpoints, including a saved foundation. Workforce follows the Work Book, timber yard, wagon and officer. The Site and Workforce suites exercise different states rather than a continuous campaign.

| Output | Sequence | Sampled seconds | Weighted FPS | View FPS range | p95 within 16.67 ms | p99 within 16.67 ms | Worst interval | Peak game RAM | Adapter memory range | GPU busy |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 2160p | Site | 20.0 | 99.0 | 82.5–113.0 | 1/4 | 0/4 | 27.52 ms | 1,944 MiB | 26,565–31,812 MiB | 97–100% |
| 2160p | House | 56.8 | 117.3 | 101.7–138.0 | 2/4 | 0/4 | 109.61 ms | 1,620 MiB | 26,405–31,643 MiB | 0–100% |
| 2160p | Stand | 48.0 | 100.0 | 79.6–114.0 | 0/4 | 0/4 | 40.43 ms | 1,583 MiB | 27,839–29,270 MiB | 98–100% |
| 2160p | Workforce | 20.0 | 131.7 | 87.4–168.1 | 3/4 | 2/4 | 27.72 ms | 1,302 MiB | 17,183–31,411 MiB | 98–100% |
| 1440p | House | 56.7 | 143.1 | 111.5–167.4 | 3/4 | 1/4 | 30.91 ms | 1,170 MiB | 22,472–28,776 MiB | 98–100% |
| 1440p | Stand | 48.0 | 166.8 | 160.6–173.4 | 4/4 | 4/4 | 39.40 ms | 1,185 MiB | 22,469–23,488 MiB | 98–100% |
| 1440p | Workforce | 20.0 | 252.0 | 179.2–343.9 | 4/4 | 4/4 | 14.33 ms | 1,190 MiB | 17,041–29,305 MiB | 58–100% |

Across the twelve 1440p views, 11 met the 60 FPS frame budget at p95 and 9 at p99. These short windows do not establish sustained 60 FPS, broader world streaming or large encounters.

The separate instrumented 1440p construction session captured a 186.8 MiB local Unreal Insights trace with frame, CPU, GPU and bookmark channels requested. Its timber-frame window measured 21.63 ms at p95 and 26.14 ms at p99. The trace is local diagnostic material. The table below uses the original runs without instrumentation. Neither run isolates the cause of the spikes.

The camera changes and screenshot writes fall outside the sampled windows. Each begins after at least 30 warm-up frames, with at least five seconds on the first view and one on later views. FPS above uses total intervals divided by total measured time. Per-view percentiles and maxima are measured wall intervals. The graphics memory and utilization readings cover the whole adapter, sampled about every 2.5 seconds. Game RAM is the peak sampled working set. These measurements alone cannot assign a particular pause to a background task.

| Output | View | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | blocked-plot | 413 | 5.00 | 82.5 | 12.11 | 12.13 | 19.00 | 23.22 | 27.52 |
| 3840 × 2160 | home-site | 486 | 5.02 | 96.9 | 10.32 | 9.81 | 19.19 | 22.66 | 24.09 |
| 3840 × 2160 | builder-cart | 519 | 5.01 | 103.6 | 9.66 | 8.77 | 19.39 | 22.83 | 24.38 |
| 3840 × 2160 | footing | 565 | 5.00 | 113.0 | 8.85 | 8.18 | 16.43 | 20.16 | 23.93 |
| 3840 × 2160 | timber-run | 2,239 | 18.29 | 122.4 | 8.17 | 7.24 | 16.22 | 21.57 | 28.06 |
| 3840 × 2160 | foundation | 1,385 | 12.85 | 107.8 | 9.28 | 8.76 | 17.46 | 22.13 | 25.93 |
| 3840 × 2160 | raising | 1,407 | 13.83 | 101.7 | 9.83 | 9.48 | 19.08 | 23.11 | 32.23 |
| 3840 × 2160 | new-home | 1,635 | 11.85 | 138.0 | 7.25 | 6.03 | 15.45 | 18.60 | 109.61 |
| 3840 × 2160 | approach | 1,242 | 12.00 | 103.5 | 9.66 | 8.65 | 21.05 | 30.26 | 36.05 |
| 3840 × 2160 | lieutenant | 956 | 12.01 | 79.6 | 12.57 | 11.80 | 24.08 | 33.78 | 40.43 |
| 3840 × 2160 | hold | 1,237 | 12.02 | 103.0 | 9.71 | 8.71 | 21.60 | 27.05 | 34.15 |
| 3840 × 2160 | withdrawal | 1,369 | 12.00 | 114.0 | 8.77 | 7.70 | 19.91 | 26.31 | 40.14 |
| 3840 × 2160 | work-book | 438 | 5.01 | 87.4 | 11.44 | 11.18 | 18.57 | 23.11 | 27.72 |
| 3840 × 2160 | timber-yard | 688 | 5.00 | 137.6 | 7.27 | 6.19 | 14.99 | 22.63 | 26.84 |
| 3840 × 2160 | delivery | 841 | 5.00 | 168.1 | 5.95 | 5.42 | 9.63 | 13.33 | 14.47 |
| 3840 × 2160 | officer | 669 | 5.01 | 133.6 | 7.49 | 7.65 | 10.71 | 12.93 | 19.35 |
| 2560 × 1440 | timber-run | 3,042 | 18.18 | 167.4 | 5.97 | 5.92 | 8.91 | 11.45 | 29.10 |
| 2560 × 1440 | foundation | 1,629 | 12.85 | 126.7 | 7.89 | 6.52 | 16.31 | 21.12 | 30.69 |
| 2560 × 1440 | raising | 1,544 | 13.85 | 111.5 | 8.97 | 7.15 | 19.04 | 23.94 | 30.91 |
| 2560 × 1440 | new-home | 1,902 | 11.84 | 160.7 | 6.22 | 5.96 | 10.35 | 17.62 | 26.51 |
| 2560 × 1440 | approach | 2,019 | 12.00 | 168.2 | 5.95 | 6.02 | 8.93 | 11.04 | 20.28 |
| 2560 × 1440 | lieutenant | 1,928 | 12.01 | 160.6 | 6.23 | 6.26 | 9.61 | 11.99 | 23.72 |
| 2560 × 1440 | hold | 1,979 | 12.00 | 164.9 | 6.06 | 6.02 | 8.91 | 12.32 | 39.40 |
| 2560 × 1440 | withdrawal | 2,082 | 12.01 | 173.4 | 5.77 | 5.71 | 9.17 | 11.54 | 18.59 |
| 2560 × 1440 | work-book | 897 | 5.00 | 179.2 | 5.58 | 5.24 | 9.20 | 11.25 | 13.37 |
| 2560 × 1440 | timber-yard | 1,720 | 5.00 | 343.9 | 2.91 | 2.27 | 6.38 | 7.73 | 11.05 |
| 2560 × 1440 | delivery | 1,434 | 5.00 | 286.7 | 3.49 | 2.73 | 6.79 | 8.76 | 11.32 |
| 2560 × 1440 | officer | 991 | 5.00 | 198.2 | 5.05 | 4.58 | 9.16 | 11.92 | 14.33 |

Source input manifest SHA-256 `5c6ea95dee411b79a0f8fe1a4d9e31b6453e5462c25ccaee188bf761c816ae48`. Reproduce with Measure-Village.ps1 using -Journey House, -Journey Stand, -WorkFrames and -Journey Site. Site was captured at 2160p only. Keep instrumented runs separate.

## Unreal 0.10.1 · A clearer crossing

We tested three sequences at two resolutions after the layout and household changes. Four windows follow a single continuous defense at each resolution. The other windows cover the care branch, Work Book, timber yard, delivery and another officer view. See the 0.10 report for the wider study.

**2160p live crossing** averaged 90.7 FPS in 48.03 sampled seconds. Scene averages spanned 80.6 to 96.2 FPS. At a 16.67 ms budget, 0 of 4 views met the target at p95 and 0 at p99. The longest interval was 76.91 ms in approach.

**1440p live crossing** averaged 116.8 FPS in 48.01 sampled seconds. Scene averages spanned 90.5 to 146.9 FPS. At a 16.67 ms budget, 1 of 4 views met the target at p95 and 0 at p99. The longest interval was 69.10 ms in lieutenant.

| Resolution | Scene | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | approach | 1,134 | 12.02 | 94.4 | 10.60 | 10.15 | 20.86 | 23.61 | 76.91 |
| 3840 × 2160 | lieutenant | 968 | 12.01 | 80.6 | 12.41 | 11.63 | 22.64 | 25.82 | 42.62 |
| 3840 × 2160 | hold | 1,154 | 12.00 | 96.2 | 10.40 | 10.25 | 18.95 | 22.70 | 27.59 |
| 3840 × 2160 | withdrawal | 1,100 | 12.01 | 91.6 | 10.91 | 10.38 | 21.12 | 24.10 | 30.98 |
| 3840 × 2160 | late-shift | 454 | 5.00 | 90.8 | 11.02 | 10.59 | 17.24 | 21.30 | 26.49 |
| 3840 × 2160 | injury | 450 | 5.00 | 89.9 | 11.12 | 10.85 | 17.52 | 21.31 | 24.02 |
| 3840 × 2160 | refuge | 535 | 5.00 | 106.9 | 9.35 | 8.52 | 16.26 | 22.33 | 34.24 |
| 3840 × 2160 | care | 623 | 5.01 | 124.4 | 8.04 | 7.49 | 14.50 | 18.13 | 23.19 |
| 3840 × 2160 | work-book | 436 | 5.00 | 87.1 | 11.48 | 11.13 | 18.12 | 21.06 | 25.35 |
| 3840 × 2160 | timber-yard | 537 | 5.00 | 107.3 | 9.32 | 9.26 | 16.04 | 20.68 | 23.98 |
| 3840 × 2160 | delivery | 1,165 | 5.00 | 232.9 | 4.29 | 3.25 | 8.54 | 11.57 | 16.13 |
| 3840 × 2160 | officer | 645 | 5.00 | 128.9 | 7.76 | 7.58 | 14.40 | 17.39 | 22.04 |
| 2560 × 1440 | approach | 1,763 | 12.00 | 146.9 | 6.81 | 5.86 | 15.89 | 21.55 | 31.81 |
| 2560 × 1440 | lieutenant | 1,242 | 12.00 | 103.5 | 9.66 | 8.32 | 20.71 | 25.45 | 69.10 |
| 2560 × 1440 | hold | 1,086 | 12.00 | 90.5 | 11.05 | 10.57 | 21.45 | 25.56 | 30.57 |
| 2560 × 1440 | withdrawal | 1,519 | 12.01 | 126.5 | 7.91 | 6.65 | 17.49 | 22.06 | 30.44 |
| 2560 × 1440 | late-shift | 494 | 5.01 | 98.7 | 10.14 | 9.95 | 20.15 | 24.25 | 29.38 |
| 2560 × 1440 | injury | 587 | 5.01 | 117.3 | 8.53 | 7.38 | 16.30 | 22.33 | 23.47 |
| 2560 × 1440 | refuge | 585 | 5.01 | 116.8 | 8.56 | 8.34 | 16.25 | 21.41 | 24.36 |
| 2560 × 1440 | care | 582 | 5.01 | 116.2 | 8.61 | 7.67 | 16.22 | 21.02 | 22.88 |
| 2560 × 1440 | work-book | 96 | 31.27 | 3.1 | 325.72 | 333.00 | 490.80 | 547.01 | 547.01 |
| 2560 × 1440 | timber-yard | 96 | 33.29 | 2.9 | 346.77 | 360.77 | 491.24 | 527.77 | 527.77 |
| 2560 × 1440 | delivery | 96 | 31.81 | 3.0 | 331.38 | 335.08 | 423.76 | 620.05 | 620.05 |
| 2560 × 1440 | officer | 96 | 29.15 | 3.3 | 303.64 | 316.58 | 389.51 | 441.94 | 441.94 |

### 1440p workforce repeat

The initial Work Book view averaged 3.07 FPS and the timber yard averaged 2.88 FPS. We repeated the same four views with the same executable, resolution and settings in a new process. The original samples remain in the table above and the raw timings. Whole-adapter load varied throughout this session. We cannot isolate a cause from these counters.

| View | Initial FPS | Repeat FPS | Repeat seconds | p50 ms | p95 ms | p99 ms | Max ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| work-book | 3.07 | 120.32 | 5.01 | 7.42 | 15.47 | 20.78 | 22.96 |
| timber-yard | 2.88 | 142.95 | 5.01 | 6.03 | 14.30 | 20.72 | 28.16 |
| delivery | 3.02 | 96.02 | 5.01 | 9.96 | 20.37 | 21.71 | 35.48 |
| officer | 3.29 | 127.15 | 5.00 | 6.68 | 16.52 | 21.60 | 26.79 |

- Initial process working set peaked at 1,659 MiB. Across 65 samples, the adapter used 26,110–30,774 MiB at 99–100% utilization (median 100%).
- Repeat process working set peaked at 1,474 MiB. Across 13 samples, the adapter used 30,861–31,656 MiB at 98–100% utilization (median 99%).

Capture a trace under controlled background load before treating the 60 FPS target as met.

### Workload and memory

Windows 11, Ryzen 9 9950X3D2, 64 GB RAM, RTX 5090, Unreal 5.9 Development. The live scene starts with 25 personal members, 18 opponents and 17 staffed places. D3D12 renders offscreen at 100% resolution with VSync and dynamic resolution off. A new game process starts for each set of four views. Each sample uses at least 96 controller ticks over at least 12 seconds during the defense or 5 seconds elsewhere. Warm-up, loading and capture writes are outside the timing windows. The averages pool intervals by elapsed time.

These samples cannot establish interactive frame pacing, long-term 60 FPS or a performance gain from the new layout. The machine ran other work during the measurements. Adapter samples include that activity.

- 2160p stand reached 1,869 MiB process working set. Across 23 samples, the whole adapter used 30,023–31,119 MiB and ran at 99–100% utilization (median 99%).
- 2160p care reached 1,596 MiB process working set. Across 12 samples, the whole adapter used 26,785–31,199 MiB and ran at 98–99% utilization (median 99%).
- 2160p workforce reached 1,602 MiB process working set. Across 13 samples, the whole adapter used 25,376–31,427 MiB and ran at 61–99% utilization (median 99%).
- 1440p stand reached 1,188 MiB process working set. Across 23 samples, the whole adapter used 26,001–31,389 MiB and ran at 84–100% utilization (median 98%).
- 1440p care reached 1,167 MiB process working set. Across 12 samples, the whole adapter used 25,673–30,890 MiB and ran at 99–100% utilization (median 99%).
- 1440p workforce reached 1,659 MiB process working set. Across 65 samples, the whole adapter used 26,110–30,774 MiB and ran at 99–100% utilization (median 100%).

### Reproduce

From the Unreal project in PowerShell 7, supply the game directory, a new output folder and the shared GPU lock path.

~~~powershell
foreach ($height in 2160,1440) {
    foreach ($journey in "Stand","Care") {
        ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/$journey-$height" -Height $height -LockPath $Lease -Journey $journey
    }
    ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/crew-$height" -Height $height -LockPath $Lease -WorkFrames
}
~~~

Build input manifest SHA-256 is fc4bc7b743f7edfdfc34797ff3db6abe1d4528045d19462513e2f5a284406d5f.

## Unreal 0.10 · Who comes home?

The packaged game loaded all four campaign images, the seated driver, 34,079 woodland instances, seven species and three landscape surfaces. We inspected the 4K captures. The primary comparison uses the same eight views at both resolutions. Four longer samples follow the same live defense through a camera change and the withdrawal. The remaining twenty-four views per resolution show the two branches of household duty, village decisions, the patrol and four points along the delivery route.

**2160p** averaged 123.3–174.2 FPS by scene. At the 16.67 ms budget for 60 FPS, 8/8 views met it at p95 and 8/8 at p99. The longest measured interval was 36.09 ms during delivery.

**1440p** averaged 163.0–433.9 FPS by scene. At the 16.67 ms budget for 60 FPS, 8/8 views met it at p95 and 8/8 at p99. The longest measured interval was 42.70 ms during work-book.

### Crossing in motion

One company of 25, a village with 17 staffed places and 18 opponents share a timed encounter. Four windows sample the running game for at least 12 seconds apiece. The first view follows the approach, the second enters Nathaniel’s view, the third returns overhead, and the fourth includes the aftermath. There is no mission reload between them. The simulation continues across the warm-up and capture gaps.

**2160p** averaged 128.8 FPS over 48.01 measured seconds. 3/4 views met 16.67 ms at p95 and 2/4 at p99. The longest interval was 29.50 ms in lieutenant. The final progress was 96 against a requirement of 60.

**1440p** averaged 247.1 FPS over 48.01 measured seconds. 4/4 views met 16.67 ms at p95 and 4/4 at p99. The longest interval was 32.99 ms in hold. The final progress was 96 against a requirement of 60.

The longest interval in the other checks was 118.29 ms at 2160p in late-shift. Runs took place at different times under changing load. Check the whole-adapter readings below before comparing resolutions. Short windows can miss stalls and do not establish sustained 60 FPS.

### Live defense

| Resolution | Scene | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | approach | 1,391 | 12.00 | 115.9 | 8.63 | 7.86 | 15.63 | 20.87 | 23.98 |
| 3840 × 2160 | lieutenant | 1,069 | 12.00 | 89.1 | 11.23 | 10.93 | 20.40 | 23.70 | 29.50 |
| 3840 × 2160 | hold | 1,994 | 12.00 | 166.2 | 6.02 | 5.79 | 8.95 | 10.81 | 13.91 |
| 3840 × 2160 | withdrawal | 1,727 | 12.00 | 143.9 | 6.95 | 7.12 | 10.05 | 12.19 | 13.23 |
| 2560 × 1440 | approach | 3,974 | 12.00 | 331.1 | 3.02 | 2.60 | 5.96 | 7.54 | 17.87 |
| 2560 × 1440 | lieutenant | 2,978 | 12.00 | 248.1 | 4.03 | 3.26 | 7.49 | 9.05 | 12.13 |
| 2560 × 1440 | hold | 2,481 | 12.00 | 206.7 | 4.84 | 4.66 | 8.28 | 10.40 | 32.99 |
| 2560 × 1440 | withdrawal | 2,428 | 12.00 | 202.3 | 4.94 | 4.54 | 7.67 | 9.28 | 12.38 |

### Primary timing runs

| Resolution | Scene | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | work-book | 617 | 5.00 | 123.3 | 8.11 | 8.15 | 10.81 | 13.03 | 19.16 |
| 3840 × 2160 | timber-yard | 775 | 5.00 | 155.0 | 6.45 | 6.19 | 9.75 | 12.04 | 15.01 |
| 3840 × 2160 | delivery | 871 | 5.00 | 174.2 | 5.74 | 5.13 | 9.44 | 11.32 | 36.09 |
| 3840 × 2160 | officer | 675 | 5.01 | 134.8 | 7.42 | 7.56 | 10.28 | 12.55 | 13.80 |
| 2560 × 1440 | work-book | 816 | 5.00 | 163.0 | 6.13 | 5.99 | 9.40 | 11.70 | 42.70 |
| 2560 × 1440 | timber-yard | 1,561 | 5.00 | 312.1 | 3.20 | 2.58 | 6.45 | 8.50 | 10.76 |
| 2560 × 1440 | delivery | 1,010 | 5.00 | 202.0 | 4.95 | 4.90 | 7.94 | 9.88 | 11.93 |
| 2560 × 1440 | officer | 1,460 | 5.00 | 291.8 | 3.43 | 2.55 | 7.33 | 9.85 | 13.94 |
| 3840 × 2160 | overview | 629 | 5.01 | 125.6 | 7.96 | 8.06 | 10.78 | 13.01 | 14.04 |
| 3840 × 2160 | village-close | 861 | 5.00 | 172.2 | 5.81 | 5.52 | 8.43 | 9.90 | 11.93 |
| 3840 × 2160 | panorama | 693 | 5.00 | 138.5 | 7.22 | 7.41 | 10.38 | 12.60 | 14.66 |
| 3840 × 2160 | crossing | 717 | 5.01 | 143.2 | 6.98 | 7.06 | 10.44 | 12.92 | 14.41 |
| 2560 × 1440 | overview | 1,886 | 5.00 | 377.1 | 2.65 | 2.62 | 3.24 | 3.58 | 3.94 |
| 2560 × 1440 | village-close | 2,171 | 5.00 | 433.9 | 2.30 | 2.19 | 3.21 | 3.77 | 4.88 |
| 2560 × 1440 | panorama | 1,798 | 5.00 | 359.4 | 2.78 | 2.41 | 5.06 | 6.79 | 8.97 |
| 2560 × 1440 | crossing | 1,249 | 5.00 | 249.6 | 4.01 | 3.63 | 7.22 | 9.36 | 18.07 |

### Other visual checks

| Resolution | Scene | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | title | 624 | 5.00 | 124.7 | 8.02 | 8.11 | 11.16 | 13.77 | 17.31 |
| 3840 × 2160 | fare | 615 | 5.01 | 122.8 | 8.14 | 8.16 | 10.83 | 12.92 | 14.94 |
| 3840 × 2160 | harvest | 622 | 5.00 | 124.4 | 8.04 | 8.14 | 10.82 | 12.86 | 15.03 |
| 3840 × 2160 | agreement | 619 | 5.00 | 123.7 | 8.09 | 8.17 | 10.94 | 13.25 | 14.91 |
| 3840 × 2160 | record | 615 | 5.00 | 123.0 | 8.13 | 8.12 | 11.62 | 14.46 | 15.73 |
| 3840 × 2160 | shift | 619 | 5.01 | 123.6 | 8.09 | 8.15 | 10.82 | 12.67 | 15.00 |
| 3840 × 2160 | household | 625 | 5.00 | 125.0 | 8.00 | 8.12 | 10.67 | 11.97 | 13.68 |
| 3840 × 2160 | decline | 623 | 5.00 | 124.6 | 8.03 | 8.14 | 11.04 | 13.39 | 15.48 |
| 3840 × 2160 | driver | 831 | 5.00 | 166.0 | 6.02 | 5.60 | 9.29 | 10.33 | 11.94 |
| 3840 × 2160 | unloading | 825 | 5.00 | 164.9 | 6.06 | 5.63 | 9.52 | 11.67 | 12.55 |
| 3840 × 2160 | turn | 823 | 5.00 | 164.6 | 6.08 | 5.80 | 9.48 | 11.90 | 15.73 |
| 3840 × 2160 | home | 908 | 5.00 | 181.5 | 5.51 | 5.06 | 8.22 | 10.47 | 11.99 |
| 3840 × 2160 | bridge-watch | 565 | 5.00 | 113.0 | 8.85 | 8.64 | 14.41 | 15.50 | 19.80 |
| 3840 × 2160 | general | 559 | 5.01 | 111.6 | 8.96 | 9.16 | 14.28 | 15.01 | 18.09 |
| 3840 × 2160 | patrol | 566 | 5.00 | 113.2 | 8.84 | 7.44 | 14.70 | 18.37 | 19.41 |
| 3840 × 2160 | companion | 556 | 5.00 | 111.1 | 9.00 | 8.75 | 14.61 | 16.04 | 18.46 |
| 2560 × 1440 | title | 1,265 | 5.00 | 253.0 | 3.95 | 3.09 | 7.53 | 9.65 | 12.07 |
| 2560 × 1440 | fare | 1,195 | 5.00 | 239.0 | 4.18 | 3.34 | 7.75 | 9.64 | 11.47 |
| 2560 × 1440 | harvest | 1,176 | 5.00 | 235.2 | 4.25 | 3.38 | 8.07 | 10.72 | 33.12 |
| 2560 × 1440 | agreement | 1,032 | 5.00 | 206.3 | 4.85 | 4.62 | 8.11 | 10.40 | 12.89 |
| 2560 × 1440 | record | 858 | 5.00 | 171.6 | 5.83 | 5.41 | 9.24 | 11.32 | 15.17 |
| 2560 × 1440 | shift | 876 | 5.00 | 175.1 | 5.71 | 5.37 | 8.45 | 10.19 | 11.91 |
| 2560 × 1440 | household | 882 | 5.00 | 176.4 | 5.67 | 5.25 | 8.73 | 10.11 | 12.17 |
| 2560 × 1440 | decline | 822 | 5.00 | 164.3 | 6.09 | 5.80 | 9.44 | 11.83 | 13.00 |
| 2560 × 1440 | driver | 900 | 5.00 | 179.9 | 5.56 | 5.47 | 8.24 | 10.29 | 23.84 |
| 2560 × 1440 | unloading | 903 | 5.00 | 180.6 | 5.54 | 5.51 | 8.26 | 9.41 | 13.14 |
| 2560 × 1440 | turn | 1,259 | 5.00 | 251.6 | 3.97 | 3.59 | 7.20 | 10.52 | 13.39 |
| 2560 × 1440 | home | 1,028 | 5.00 | 205.5 | 4.87 | 4.75 | 7.34 | 8.88 | 15.84 |
| 2560 × 1440 | bridge-watch | 1,028 | 5.00 | 205.5 | 4.87 | 4.54 | 7.17 | 8.98 | 11.69 |
| 2560 × 1440 | general | 1,011 | 5.00 | 202.1 | 4.95 | 4.47 | 7.97 | 10.53 | 38.01 |
| 2560 × 1440 | patrol | 1,039 | 5.00 | 207.7 | 4.82 | 4.42 | 7.31 | 8.85 | 11.12 |
| 2560 × 1440 | companion | 1,063 | 5.01 | 212.3 | 4.71 | 4.39 | 7.03 | 8.59 | 11.23 |
| 3840 × 2160 | who-comes-home | 629 | 5.00 | 125.8 | 7.95 | 8.10 | 10.68 | 12.34 | 13.20 |
| 3840 × 2160 | shelter | 620 | 5.01 | 123.7 | 8.08 | 8.13 | 11.36 | 14.08 | 17.14 |
| 3840 × 2160 | relief | 628 | 5.00 | 125.5 | 7.97 | 8.11 | 10.66 | 12.66 | 14.41 |
| 3840 × 2160 | returned | 620 | 5.00 | 123.9 | 8.07 | 8.15 | 10.77 | 12.62 | 14.04 |
| 3840 × 2160 | late-shift | 406 | 5.01 | 81.0 | 12.34 | 12.02 | 22.33 | 27.30 | 118.29 |
| 3840 × 2160 | injury | 442 | 5.00 | 88.4 | 11.31 | 10.94 | 20.09 | 25.49 | 36.43 |
| 3840 × 2160 | refuge | 477 | 5.01 | 95.3 | 10.49 | 9.44 | 17.56 | 24.56 | 28.64 |
| 3840 × 2160 | care | 459 | 5.00 | 91.8 | 10.90 | 10.34 | 17.65 | 21.74 | 27.63 |
| 2560 × 1440 | who-comes-home | 784 | 5.01 | 156.5 | 6.39 | 5.33 | 13.62 | 21.91 | 28.55 |
| 2560 × 1440 | shelter | 825 | 5.00 | 165.0 | 6.06 | 5.08 | 13.16 | 17.84 | 25.14 |
| 2560 × 1440 | relief | 628 | 5.00 | 125.5 | 7.96 | 6.92 | 15.39 | 19.25 | 23.06 |
| 2560 × 1440 | returned | 649 | 5.00 | 129.7 | 7.71 | 6.96 | 15.35 | 20.98 | 25.05 |
| 2560 × 1440 | late-shift | 657 | 5.00 | 131.3 | 7.62 | 6.83 | 15.04 | 20.86 | 25.14 |
| 2560 × 1440 | injury | 656 | 5.00 | 131.2 | 7.62 | 6.79 | 15.04 | 19.51 | 23.21 |
| 2560 × 1440 | refuge | 588 | 5.01 | 117.3 | 8.52 | 7.10 | 18.00 | 22.41 | 58.69 |
| 2560 × 1440 | care | 615 | 5.01 | 122.8 | 8.14 | 7.04 | 16.25 | 20.13 | 43.96 |

### Workload and method

We measured a starter village with six plots, 24 personal companions and an active cast. The workforce run adds a farm, transfers Jonas Fiske to a timber yard, inspects the paused Work Book, follows the crew and delivery in motion and switches to a lieutenant during a timed defense. The four household runs hold the clock on each page and advance the campaign between captures. The watch study checks seven members in each outcome at the same time after the letter. It also captures two service records. The haul study freezes four simulation positions, including the unloaded stop and both turns. We exclude the 24 held views and four live defense windows per resolution from the eight-view performance range.

Windows 11, Ryzen 9 9950X3D2, 64 GB RAM, GeForce RTX 5090. Each run opened a new 5.9 Windows Development process with offscreen D3D12 at 100% internal resolution. VSync and dynamic resolution were off. The script reuses the quality settings of the launchers. The first camera waited five seconds and 30 frames and later views waited at least one second and 30 frames. Each window covers at least 96 controller tick intervals and five seconds, or twelve seconds during the live defense. FPS uses the interval count divided by elapsed time. The test excludes startup, the explicit warm-up and screenshot writes. Other background work can still affect the measurements.

The tests measure short frame intervals in a single settlement under the current machine load. They do not establish sustained play, input latency, GPU-only render times, presented frame pacing or battle-scale performance. The earlier 0.8 overview showed a severe slowdown on a repeat. A short run cannot rule out further stalls.

### Memory and GPU load

- 2160p workforce reached 1,580 MiB of process working set. Across 13 device samples, 30,023–31,242 MiB of adapter memory was in use. GPU utilization was 99–100% (median 99%).
- 1440p workforce reached 1,179 MiB of process working set. Across 12 device samples, 27,140–31,315 MiB of adapter memory was in use. GPU utilization was 94–100% (median 98.5%).
- 2160p village reached 1,628 MiB of process working set. Across 13 device samples, 29,959–31,177 MiB of adapter memory was in use. GPU utilization was 99–100% (median 99%).
- 1440p village reached 1,176 MiB of process working set. Across 12 device samples, 1,757–7,307 MiB of adapter memory was in use. GPU utilization was 5–98% (median 92.5%).
- 2160p fare reached 1,206 MiB of process working set. Across 13 device samples, 25,327–26,573 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 2160p feed reached 1,242 MiB of process working set. Across 13 device samples, 25,343–26,568 MiB of adapter memory was in use. GPU utilization was 99–100% (median 99%).
- 2160p haul reached 1,747 MiB of process working set. Across 13 device samples, 30,337–31,426 MiB of adapter memory was in use. GPU utilization was 99–100% (median 99%).
- 2160p watch reached 1,805 MiB of process working set. Across 12 device samples, 30,503–31,656 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 1440p fare reached 1,139 MiB of process working set. Across 12 device samples, 1,351–31,431 MiB of adapter memory was in use. GPU utilization was 1–99% (median 96.5%).
- 1440p feed reached 1,170 MiB of process working set. Across 12 device samples, 30,303–31,323 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 1440p haul reached 1,186 MiB of process working set. Across 13 device samples, 23,066–28,794 MiB of adapter memory was in use. GPU utilization was 1–100% (median 98%).
- 1440p watch reached 1,162 MiB of process working set. Across 12 device samples, 25,342–26,426 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 2160p shelter reached 1,602 MiB of process working set. Across 13 device samples, 26,248–27,551 MiB of adapter memory was in use. GPU utilization was 99–100% (median 99%).
- 2160p care reached 1,597 MiB of process working set. Across 12 device samples, 26,356–31,525 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 2160p stand reached 1,593 MiB of process working set. Across 24 device samples, 26,359–30,746 MiB of adapter memory was in use. GPU utilization was 26–100% (median 99%).
- 1440p shelter reached 1,144 MiB of process working set. Across 12 device samples, 14,572–31,383 MiB of adapter memory was in use. GPU utilization was 98–99% (median 99%).
- 1440p care reached 1,173 MiB of process working set. Across 12 device samples, 30,302–31,326 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 1440p stand reached 1,145 MiB of process working set. Across 23 device samples, 2,378–31,422 MiB of adapter memory was in use. GPU utilization was 73–100% (median 98%).

The working set measures resident system memory. Whole-adapter measurements cover other applications as well as loading and capture. Variation in concurrent work makes direct speedup claims unreliable.

### Reproduce

From the Unreal project in PowerShell 7, point $GameDir at the extracted development folder, $Lease at the shared GPU lock path and $Run at a new results folder.

~~~powershell
foreach ($height in 2160,1440) {
    ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/crew-$height" -Height $height -LockPath $Lease -WorkFrames
    ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/village-$height" -Height $height -LockPath $Lease
}
foreach ($height in 2160,1440) {
    foreach ($journey in "Fare","Feed","Haul","Watch","Shelter","Care","Stand") {
        ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/$journey-$height" -Height $height -LockPath $Lease -Journey $journey
    }
}
~~~

Build input manifest SHA-256 is 36c9be3578ffd1984beec272194bbf6093123c9757846150afd73bddefbed49c.

## Unreal 0.9 · The Sawyer household

The packaged game loaded all four campaign images, the seated driver, 34,079 woodland instances, seven species and three landscape surfaces. We inspected the 4K captures. The primary comparison uses the same eight views at both resolutions. Sixteen additional scenes at each resolution document chapter decisions, production and the stages of the delivery.

**2160p** averaged 124.5–201.6 FPS by scene. At the 16.67 ms budget for 60 FPS, 8/8 views met it at p95 and 8/8 at p99. The longest measured interval was 27.14 ms during panorama.

**1440p** averaged 76.3–194.0 FPS by scene. At the 16.67 ms budget for 60 FPS, 6/8 views met it at p95 and 2/8 at p99. The longest measured interval was 40.55 ms during village-close.

**Hitches outside the primary views.** The 4K title averaged 39.9 FPS with p95 of 162.31 ms. A held 1440p home view had a 527.56 ms interval. The 1440p bridge watch averaged just 17.1 FPS. Across that run the whole adapter showed 31,550–31,937 MiB in use at 99–100% utilization, compared with 24,944–26,188 MiB during the 4K watch. The measurements cannot assign a cause to these stalls. The 4K and 1440p runs took place at different times under changing load. The higher 4K average in some matched views does not establish a resolution advantage. Repeat under controlled load and trace the stalls before choosing a sustained quality preset.

### Primary timing runs

| Resolution | Scene | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | work-book | 1,008 | 5.00 | 201.5 | 4.96 | 4.15 | 9.23 | 12.29 | 14.30 |
| 3840 × 2160 | timber-yard | 1,009 | 5.01 | 201.6 | 4.96 | 4.29 | 9.01 | 10.39 | 14.73 |
| 3840 × 2160 | delivery | 917 | 5.00 | 183.3 | 5.45 | 5.04 | 9.25 | 10.49 | 11.91 |
| 3840 × 2160 | officer | 712 | 5.00 | 142.2 | 7.03 | 7.13 | 12.24 | 14.22 | 17.33 |
| 2560 × 1440 | work-book | 836 | 5.00 | 167.2 | 5.98 | 5.62 | 9.54 | 11.35 | 21.49 |
| 2560 × 1440 | timber-yard | 971 | 5.00 | 194.0 | 5.15 | 4.61 | 9.09 | 11.43 | 20.33 |
| 2560 × 1440 | delivery | 389 | 5.00 | 77.8 | 12.86 | 12.10 | 20.73 | 27.55 | 29.10 |
| 2560 × 1440 | officer | 641 | 5.00 | 128.2 | 7.80 | 6.95 | 16.48 | 20.37 | 22.44 |
| 3840 × 2160 | overview | 623 | 5.00 | 124.5 | 8.03 | 8.08 | 11.94 | 13.14 | 19.80 |
| 3840 × 2160 | village-close | 837 | 5.00 | 167.3 | 5.98 | 5.56 | 9.26 | 10.64 | 12.91 |
| 3840 × 2160 | panorama | 689 | 5.00 | 137.7 | 7.26 | 7.23 | 10.53 | 12.74 | 27.14 |
| 3840 × 2160 | crossing | 688 | 5.00 | 137.6 | 7.27 | 7.34 | 11.47 | 14.25 | 19.34 |
| 2560 × 1440 | overview | 546 | 5.00 | 109.1 | 9.16 | 8.85 | 16.44 | 19.44 | 21.40 |
| 2560 × 1440 | village-close | 382 | 5.01 | 76.3 | 13.11 | 12.64 | 21.15 | 25.20 | 40.55 |
| 2560 × 1440 | panorama | 566 | 5.00 | 113.2 | 8.84 | 8.57 | 16.09 | 20.43 | 22.40 |
| 2560 × 1440 | crossing | 629 | 5.00 | 125.8 | 7.95 | 7.25 | 15.08 | 19.93 | 26.72 |

### Additional visual checks

| Resolution | Scene | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | title | 200 | 5.01 | 39.9 | 25.04 | 11.43 | 162.31 | 175.51 | 185.50 |
| 3840 × 2160 | fare | 454 | 5.01 | 90.7 | 11.03 | 10.40 | 17.94 | 23.02 | 25.79 |
| 3840 × 2160 | harvest | 429 | 5.01 | 85.6 | 11.69 | 11.68 | 18.41 | 23.16 | 30.73 |
| 3840 × 2160 | agreement | 438 | 5.01 | 87.4 | 11.44 | 10.97 | 18.75 | 25.14 | 32.80 |
| 3840 × 2160 | record | 617 | 5.01 | 123.2 | 8.12 | 8.14 | 11.76 | 13.50 | 15.36 |
| 3840 × 2160 | shift | 618 | 5.01 | 123.4 | 8.11 | 8.12 | 12.40 | 14.05 | 17.01 |
| 3840 × 2160 | household | 623 | 5.00 | 124.5 | 8.03 | 8.15 | 11.34 | 13.14 | 15.58 |
| 3840 × 2160 | decline | 602 | 5.01 | 120.3 | 8.31 | 8.18 | 12.16 | 13.83 | 23.02 |
| 3840 × 2160 | driver | 787 | 5.00 | 157.3 | 6.36 | 6.11 | 10.38 | 12.48 | 16.55 |
| 3840 × 2160 | unloading | 781 | 5.00 | 156.1 | 6.41 | 6.07 | 10.41 | 12.18 | 13.71 |
| 3840 × 2160 | turn | 818 | 5.00 | 163.5 | 6.12 | 5.88 | 9.62 | 11.79 | 17.96 |
| 3840 × 2160 | home | 842 | 5.00 | 168.3 | 5.94 | 5.33 | 9.50 | 11.71 | 13.40 |
| 3840 × 2160 | bridge-watch | 809 | 5.01 | 161.5 | 6.19 | 5.89 | 9.60 | 11.74 | 13.99 |
| 3840 × 2160 | general | 795 | 5.00 | 159.0 | 6.29 | 6.00 | 9.92 | 11.88 | 13.31 |
| 3840 × 2160 | patrol | 781 | 5.01 | 155.8 | 6.42 | 6.27 | 9.97 | 11.96 | 12.55 |
| 3840 × 2160 | companion | 780 | 5.00 | 156.0 | 6.41 | 6.21 | 10.04 | 13.28 | 14.85 |
| 2560 × 1440 | title | 883 | 5.01 | 176.4 | 5.67 | 5.22 | 9.10 | 11.58 | 13.74 |
| 2560 × 1440 | fare | 845 | 5.00 | 168.9 | 5.92 | 5.37 | 9.56 | 11.96 | 16.35 |
| 2560 × 1440 | harvest | 858 | 5.00 | 171.5 | 5.83 | 5.36 | 9.27 | 11.49 | 12.81 |
| 2560 × 1440 | agreement | 834 | 5.01 | 166.4 | 6.01 | 5.66 | 9.62 | 11.81 | 17.65 |
| 2560 × 1440 | record | 849 | 5.00 | 169.6 | 5.89 | 5.49 | 9.42 | 11.81 | 19.77 |
| 2560 × 1440 | shift | 870 | 5.01 | 173.7 | 5.76 | 5.34 | 9.34 | 11.68 | 19.49 |
| 2560 × 1440 | household | 848 | 5.00 | 169.5 | 5.90 | 5.37 | 9.78 | 12.47 | 14.16 |
| 2560 × 1440 | decline | 834 | 5.01 | 166.6 | 6.00 | 5.60 | 9.54 | 11.59 | 17.51 |
| 2560 × 1440 | driver | 966 | 5.00 | 193.1 | 5.18 | 4.95 | 8.53 | 10.76 | 13.61 |
| 2560 × 1440 | unloading | 980 | 5.00 | 195.9 | 5.10 | 4.62 | 8.85 | 11.05 | 15.68 |
| 2560 × 1440 | turn | 980 | 5.33 | 183.8 | 5.44 | 4.18 | 10.19 | 14.50 | 439.84 |
| 2560 × 1440 | home | 594 | 5.02 | 118.4 | 8.45 | 2.96 | 19.36 | 34.94 | 527.56 |
| 2560 × 1440 | bridge-watch | 96 | 5.63 | 17.1 | 58.62 | 15.77 | 244.56 | 294.28 | 294.28 |
| 2560 × 1440 | general | 356 | 5.00 | 71.2 | 14.05 | 13.79 | 22.88 | 31.51 | 34.61 |
| 2560 × 1440 | patrol | 362 | 5.01 | 72.2 | 13.84 | 13.64 | 22.66 | 26.75 | 32.39 |
| 2560 × 1440 | companion | 335 | 5.01 | 66.8 | 14.96 | 14.33 | 24.77 | 30.86 | 34.71 |

### Workload and method

We measured a starter village with six plots, 24 personal companions and an active cast. The workforce run adds a farm, transfers Jonas Fiske to a timber yard, inspects the paused Work Book, follows the crew and delivery in motion and switches to a lieutenant during a timed defense. The two additional household runs hold the clock on each page and advance the campaign between captures. The watch study checks seven members in each outcome at the same time after the letter. It also captures two service records. The haul study freezes four simulation positions, including the unloaded stop and both turns. We exclude these sixteen additional views per resolution from the eight-view performance range.

Windows 11, Ryzen 9 9950X3D2, 64 GB RAM, GeForce RTX 5090. Each run opened a new 5.9 Windows Development process with offscreen D3D12 at 100% internal resolution. VSync and dynamic resolution were off. The script reuses the quality settings of the launchers. The first camera waited five seconds and 30 frames and later views waited at least one second and 30 frames. Each sample then covered at least 96 controller tick intervals and five seconds. FPS uses the interval count divided by elapsed time. The test excludes startup, the explicit warm-up and screenshot writes. Other background work can still affect the measurements.

The tests measure short frame intervals in a single settlement under the current machine load. They do not establish sustained play, input latency, GPU-only render times, presented frame pacing or battle-scale performance. The earlier 0.8 overview showed a severe slowdown on a repeat. A short run cannot rule out further stalls.

### Memory and GPU load

- 2160p workforce reached 1,266 MiB of process working set. Across 13 device samples, 14,992–31,344 MiB of adapter memory was in use. GPU utilization was 97–100% (median 99%).
- 1440p workforce reached 1,192 MiB of process working set. Across 12 device samples, 24,962–31,217 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 2160p village reached 1,620 MiB of process working set. Across 13 device samples, 30,089–31,334 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 1440p village reached 1,389 MiB of process working set. Across 13 device samples, 26,238–31,187 MiB of adapter memory was in use. GPU utilization was 37–99% (median 98%).
- 2160p fare reached 2,036 MiB of process working set. Across 14 device samples, 30,539–31,899 MiB of adapter memory was in use. GPU utilization was 99–100% (median 99%).
- 2160p feed reached 1,269 MiB of process working set. Across 12 device samples, 24,953–26,256 MiB of adapter memory was in use. GPU utilization was 99–100% (median 99%).
- 2160p haul reached 1,272 MiB of process working set. Across 13 device samples, 24,960–26,247 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 2160p watch reached 1,229 MiB of process working set. Across 12 device samples, 24,944–26,188 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 1440p fare reached 1,193 MiB of process working set. Across 12 device samples, 29,954–30,983 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 1440p feed reached 1,215 MiB of process working set. Across 12 device samples, 29,971–30,982 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 1440p haul reached 1,172 MiB of process working set. Across 13 device samples, 29,945–32,076 MiB of adapter memory was in use. GPU utilization was 81–100% (median 99%).
- 1440p watch reached 1,780 MiB of process working set. Across 13 device samples, 31,550–31,937 MiB of adapter memory was in use. GPU utilization was 99–100% (median 99%).

The working set measures resident system memory. Whole-adapter measurements cover other applications as well as loading and capture. Variation in concurrent work makes direct speedup claims unreliable.

### Reproduce

From the Unreal project in PowerShell 7, point $GameDir at the extracted development folder, $Lease at the shared GPU lock path and $Run at a new results folder.

~~~powershell
foreach ($height in 2160,1440) {
    ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/crew-$height" -Height $height -LockPath $Lease -WorkFrames
    ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/village-$height" -Height $height -LockPath $Lease
}
foreach ($height in 2160,1440) {
    foreach ($journey in "Fare","Feed","Haul","Watch") {
        ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/$journey-$height" -Height $height -LockPath $Lease -Journey $journey
    }
}
~~~

Build input manifest SHA-256 is 90e67e68d0592af180799601785aa4c113ae6346de62cd100afb6faa3fae73b0.

## Unreal 0.8 · Woodland and crossing

The 0.8 Windows Development game loaded the seven original Blender models, three new landscape materials and 34,118 static instances. Each capture verified those loads. The workforce sequence also required the selected civilian marker in the timber yard.

**2160p** averaged 79.8–141.5 FPS by scene. At the 16.67 ms budget for 60 FPS, 3/8 views met it at p95 and 1/8 met it at p99. The longest observed interval was 473.77 ms in the overview.

**1440p** averaged 160.8–305.2 FPS by scene. At the 16.67 ms budget for 60 FPS, 8/8 views met it at p95 and 8/8 met it at p99. The longest observed interval was 25.15 ms in the officer view.

| Resolution | Scene | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | work-book | 399 | 5.00 | 79.8 | 12.54 | 12.48 | 20.67 | 30.30 | 38.77 |
| 3840 × 2160 | timber-yard | 511 | 5.01 | 102.0 | 9.80 | 9.13 | 18.34 | 24.06 | 34.62 |
| 3840 × 2160 | delivery | 708 | 5.00 | 141.5 | 7.07 | 6.27 | 15.98 | 22.27 | 35.82 |
| 3840 × 2160 | officer | 598 | 5.01 | 119.5 | 8.37 | 6.93 | 19.32 | 26.82 | 35.66 |
| 2560 × 1440 | work-book | 1,368 | 5.00 | 273.6 | 3.65 | 3.00 | 7.39 | 9.44 | 14.42 |
| 2560 × 1440 | timber-yard | 1,526 | 5.00 | 305.2 | 3.28 | 2.49 | 6.76 | 8.36 | 11.85 |
| 2560 × 1440 | delivery | 1,223 | 5.00 | 244.5 | 4.09 | 3.74 | 8.02 | 9.99 | 13.14 |
| 2560 × 1440 | officer | 995 | 5.00 | 198.8 | 5.03 | 4.57 | 9.41 | 11.60 | 25.15 |
| 3840 × 2160 | overview | 471 | 5.00 | 94.2 | 10.62 | 7.62 | 22.24 | 34.44 | 473.77 |
| 3840 × 2160 | village-close | 606 | 5.00 | 121.1 | 8.26 | 7.74 | 15.95 | 19.09 | 23.04 |
| 3840 × 2160 | panorama | 481 | 5.00 | 96.2 | 10.40 | 9.84 | 18.19 | 23.02 | 32.64 |
| 3840 × 2160 | crossing | 693 | 5.00 | 138.5 | 7.22 | 7.00 | 12.24 | 14.40 | 19.44 |
| 2560 × 1440 | overview | 804 | 5.00 | 160.8 | 6.22 | 6.01 | 10.11 | 12.51 | 22.94 |
| 2560 × 1440 | village-close | 897 | 5.00 | 179.2 | 5.58 | 5.87 | 8.52 | 10.23 | 12.97 |
| 2560 × 1440 | panorama | 921 | 5.01 | 184.0 | 5.43 | 4.93 | 9.10 | 11.26 | 18.02 |
| 2560 × 1440 | crossing | 911 | 5.01 | 182.0 | 5.50 | 4.94 | 9.08 | 11.49 | 13.29 |

### Second 4K village run

We repeated the same four village cameras in a separate process after the overview hit a 474 ms hitch. The first view slowed to 5.84 FPS for 16.43 seconds. The next three averaged 126–135 FPS. All four appear below, separate from the original eight 4K results.

| 4K repeat | Intervals | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| overview | 96 | 16.43 | 5.84 | 171.11 | 237.11 | 332.53 | 521.68 | 521.68 |
| village-close | 668 | 5.00 | 133.50 | 7.49 | 6.88 | 14.66 | 20.42 | 26.12 |
| panorama | 630 | 5.00 | 125.92 | 7.94 | 7.90 | 12.33 | 14.45 | 17.74 |
| crossing | 676 | 5.00 | 135.10 | 7.40 | 7.48 | 12.15 | 14.08 | 24.91 |

The repeat reached 2,024 MiB in the game process. The adapter reported 26,308–31,065 MiB in use across all applications and 90–100% utilization. Memory in use was near 31,000 MiB during the slowdown and fell to about 26,300 MiB later in the run. The readings do not establish its cause. Use 1440p for more consistent play on this PC under these conditions. Repeat with the GPU idle before tuning the 4K preset.

### Workload and limitations

The village run uses six starting plots and a 24-person company. The workforce run adds a farm and transfers Jonas to the timber yard. The open Work Book holds simulation time. Its Show site camera frames the yard and tracks his name. The script hires a local, settles petitions and follows the moving delivery at the bridge. It advances chapter time between views to reach the lieutenant during a timed defense. The defense uses a pressure calculation and a small set of displayed opponents. These are short samples of one village. A 5,000-person battle and sustained interactive 60 FPS remain unverified.

Windows 11, AMD Ryzen 9 9950X3D2, 64 GB RAM, NVIDIA GeForce RTX 5090. The packaged development client used offscreen D3D12, the same quality settings as the two optional launchers, 100% internal resolution, fixed output dimensions and VSync off. It recorded controller tick intervals using the high-resolution platform clock. Each first camera waited at least five seconds and 30 frames before measuring. Subsequent cameras waited at least one second and 30 frames. Every sample window then ran for at least five seconds and 96 intervals. FPS is count divided by elapsed sample time. PNG writes and launch time are outside the timing window. Presented frame pacing, GPU-only time and input latency require separate tests.

### Memory and GPU load

- 2160p workforce reached 1,702 MiB of process working set. Across 13 device samples, 25,544–31,466 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).
- 1440p workforce reached 1,376 MiB of process working set. Across 12 device samples, 10,627–31,526 MiB of adapter memory was in use. GPU utilization was 60–99% (median 98%).
- 2160p village reached 2,602 MiB of process working set. Across 15 device samples, 26,334–32,083 MiB of adapter memory was in use. GPU utilization was 96–100% (median 99%).
- 1440p village reached 1,180 MiB of process working set. Across 12 device samples, 25,180–26,216 MiB of adapter memory was in use. GPU utilization was 98–100% (median 99%).

The working set measures resident system memory. Whole-adapter samples cover all applications, loading and capture. Their totals cannot be assigned to this game. Differences between runs can reflect concurrent activity, so a cross-version FPS ratio would be misleading.

### Reproduce

Use PowerShell 7 in the Unreal project with the game folder, a shared GPU lease path and a fresh results directory. The test uses temporary saves and hidden offscreen windows.

```powershell
foreach ($height in 2160,1440) {
    ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/crew-$height" -Height $height -LockPath $Lease -WorkFrames
    ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/village-$height" -Height $height -LockPath $Lease
}
```

Build input manifest SHA-256 is `f096bf2433d3710aba4d67f84c6769b0c54afc653993d724ab92f568ee064a47`.

## Unreal 0.7 · The Return Fare

The first run at **4K** averaged **76.9–182.1 FPS** across individual views. At p95, 4/4 views met the 16.67 ms frame budget. At p99, 2/4 met it. The highest p99 was 287.55 ms in work-book. The longest single interval was 707.50 ms in officer.

The repeat at **4K** averaged **95.9–127.7 FPS** across individual views. At p95, 2/4 views met the 16.67 ms frame budget. At p99, 0/4 met it. The highest p99 was 58.72 ms in work-book. The longest single interval was 67.22 ms in work-book.

The **1440p** run averaged **187.9–273.9 FPS** across individual views. At p95, 4/4 views met the 16.67 ms frame budget. At p99, 4/4 met it. The highest p99 was 11.90 ms in work-book. The longest single interval was 25.65 ms in timber-yard.

These are short, scripted, offscreen tests on the same PC. Background GPU use varies between runs. Treat the results as samples of this chapter. A sustained, interactive 60 FPS session and large battles need separate testing.

| Pixels | Camera | Frames | Seconds | FPS | Mean ms | p50 ms | p95 ms | p99 ms | Max ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 3840 × 2160 | work-book | 385 | 5.00 | 76.9 | 13.00 | 6.72 | 11.77 | 287.55 | 308.23 |
| 3840 × 2160 | timber-yard | 911 | 5.00 | 182.1 | 5.49 | 4.95 | 9.32 | 11.99 | 14.27 |
| 3840 × 2160 | delivery | 907 | 5.00 | 181.3 | 5.51 | 4.96 | 9.04 | 12.18 | 28.50 |
| 3840 × 2160 | officer | 640 | 5.00 | 127.9 | 7.82 | 5.79 | 10.57 | 42.01 | 707.50 |
| 2560 × 1440 | work-book | 971 | 5.00 | 194.2 | 5.15 | 4.61 | 8.58 | 11.90 | 17.81 |
| 2560 × 1440 | timber-yard | 940 | 5.00 | 187.9 | 5.32 | 5.14 | 8.71 | 11.00 | 25.65 |
| 2560 × 1440 | delivery | 969 | 5.00 | 193.8 | 5.16 | 5.20 | 8.31 | 11.43 | 17.85 |
| 2560 × 1440 | officer | 1,370 | 5.00 | 273.9 | 3.65 | 2.73 | 7.81 | 9.42 | 21.18 |
| 3840 × 2160 | work-book (repeat) | 480 | 5.00 | 95.9 | 10.42 | 5.55 | 47.74 | 58.72 | 67.22 |
| 3840 × 2160 | timber-yard (repeat) | 640 | 5.01 | 127.7 | 7.83 | 7.20 | 15.25 | 19.84 | 26.75 |
| 3840 × 2160 | delivery (repeat) | 630 | 5.00 | 125.9 | 7.94 | 7.13 | 15.76 | 19.26 | 22.92 |
| 3840 × 2160 | officer (repeat) | 544 | 5.01 | 108.7 | 9.20 | 8.37 | 17.87 | 21.52 | 22.62 |
| 3840 × 2160 | overview | 734 | 5.00 | 146.7 | 6.82 | 6.71 | 11.49 | 12.88 | 21.48 |
| 3840 × 2160 | village-close | 939 | 5.01 | 187.6 | 5.33 | 4.92 | 8.69 | 10.13 | 19.61 |
| 3840 × 2160 | panorama | 764 | 5.01 | 152.5 | 6.56 | 6.60 | 10.69 | 13.34 | 14.73 |
| 3840 × 2160 | crossing | 835 | 5.00 | 167.0 | 5.99 | 5.43 | 9.56 | 11.76 | 14.40 |

### What ran

A new chapter starts with six developed plots and 24 company members. The script builds another farm and moves Jonas to the timber yard. The Work Book holds simulation time. The yard view resumes simulation, then the delivery camera follows a loaded wagon with the HUD hidden. The script recruits one local and advances story time between views to reach the crossing for the lieutenant’s first-person view. The defense uses an abstract timer and supply rules. These captures do not measure a simulated enemy army.

The separate village run uses four cameras at the beginning of the chapter with no staffing input. The panorama and crossing views hide the HUD.

The Ryzen 9 9950X3D2 system has 64 GB RAM and a GeForce RTX 5090. The packaged Unreal 5.9.0 Win64 Development game uses offscreen D3D12, fixed native resolution, the bundled ultra preset, 100% screen percentage and VSync off. PNG sizes, hashes and four success markers per run were verified.

Frame intervals use the Windows high-resolution clock between player controller ticks. The first camera warms up for at least five seconds and 30 frames, subsequent cameras for one second and 30 frames. Each camera then samples at least five seconds and 96 intervals. FPS equals samples divided by their total duration. Loading and the PNG write are excluded. Presentation latency, GPU-only time, low-end PCs and prolonged play remain unmeasured.

### Memory and competing load

- The 2160p workforce run reached 2,248 MiB of process working set. Across 14 whole-adapter samples, memory used ranged from 31,078 to 31,940 MiB and GPU utilization from 98% to 100% (median 99%).
- The 1440p workforce run reached 1,384 MiB of process working set. Across 12 whole-adapter samples, memory used ranged from 29,979 to 31,171 MiB and GPU utilization from 80% to 100% (median 98%).
- The 2160p workforce repeat run reached 1,653 MiB of process working set. Across 13 whole-adapter samples, memory used ranged from 16,367 to 31,362 MiB and GPU utilization from 63% to 100% (median 99%).
- The 2160p village run reached 1,225 MiB of process working set. Across 13 whole-adapter samples, memory used ranged from 25,215 to 26,430 MiB and GPU utilization from 98% to 100% (median 99%).

Working set is resident system memory. Adapter samples include all other applications, startup, warm-up and capture. They cannot isolate the game’s VRAM use. No other applications were stopped for this test.

### Reproduce

Use PowerShell 7 from the Unreal project root and the packaged Development folder. Choose a new results directory for each run and the same GPU lock for all runs. Omit `-WorkFrames` for the original village cameras.

```powershell
foreach ($height in 2160,1440) {
    ./Tools/Release/Measure-Village.ps1 -GameDir $GameDir -OutputDir "$Run/crew-$height" -LockPath $Lease -Height $height -WorkFrames
}
```

The verified input manifest for this package has SHA-256 `64f23ccbd73586296c961e7e1f252b5da1c3bbe4c8da1851fdc9c2aa808ab8ac`. The two host test scripts subsequently gained timeout cleanup. The only later change to the game source was removal of a trailing blank line.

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
