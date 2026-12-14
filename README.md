# Revolutionary

A single-player Revolutionary War PC game in development: build a colonial city, sustain an army, command from above, and fight as officers you know.

**Current status: playable Godot mechanics prototype with temporary procedural art.** This is not the finished AAA game. Unreal Engine remains a proposed production direction; a migration would be deliberate work, not an automatic conversion.

## Play the prototype

Use Godot **4.7.2**. Open `prototype/project.godot` and press F6/F5, or on Windows run:

```powershell
./tools/run.ps1
# Or specify the engine:
./tools/run.ps1 -Godot 'C:\path\to\Godot_v4.7.2-stable_win64.exe'
```

Choose one of seven starting villages. Build farms, timber yards, workshops, houses and supply depots. Recruit local townspeople or outside volunteers, observe the automatic supply wagon, and start a village defense. Lead the lieutenant or sergeant personally, or direct the militia from overhead.

| Control | Action |
| --- | --- |
| WASD | Pan in command view; walk in officer view |
| Shift | Faster pan / run |
| Mouse wheel | Command camera zoom |
| Middle mouse drag | Pan |
| Right click | Move militia; aim in officer view |
| Left click | Place selected building; fire in officer view |
| Tab | Switch officer / command view |
| Escape | Cancel placement or return to command |
| Space | Tactical pause |
| M | World overview, without teleporting |
| Home | Return camera to the village |
| F5 / F9 | Save / load campaign |

The native Windows build uses the same source and can run without an editor. Saves normally live in Godot's per-user `app_userdata` directory. Test commands pass an explicit temporary save path.

## Implemented

- Seven selectable starts on one continuous **compressed terrain scaffold**, with no region-switch loading. Only the selected home village has detailed gameplay content.
- Farms, timber and arms production; construction costs; workforce changes; local and outside recruitment.
- Separate city stores, wagon cargo and army reserve. Route interruption preserves undelivered cargo. Soldiers receive actual cartridges from army reserve.
- Named founder, adult-son lieutenant and trusted sergeant, with persistent wounds and loyalty records. Dynasty mechanics are a later milestone.
- Command movement, courier delays based on distance to troops, first-person officer movement/aim/fire, finite cartridges, 18-second reload, shared health, pause and slow motion.
- Formation-based simplified combat and casualties. The current targeting model approximates combat statistically; realistic ballistics, cover and full tactical AI are not complete.
- Save/load including city state, cargo, battle state, officers and pending orders; validated data before applying a save.
- Separate CPU simulation and GPU instancing benchmarks for 15,000 soldiers. These do not establish full-game performance at that scale.

## Still to build

The full historical thirteen-colony landscape, terrain streaming, detailed cities and civilians, occupation/retreat/recapture, founder succession, deeper officer relationships, formation selection/facing, authentic ballistics, artillery, cavalry, navigation around obstacles, finished art/animation/audio, and a complete historical/alternate-history campaign.

The prototype intentionally uses compressed geography and simple procedural forms. It establishes connected systems and testable limits rather than claiming a complete world or finished production art.

## Design and Google production handoff

- [Master game prompt](docs/MASTER_PROMPT.md)
- [Gemini Neon + Nano Banana mega prompt](docs/GOOGLE_NEON_MEGA_PROMPT.md)
- [Scale architecture and migration considerations](docs/SCALE_ARCHITECTURE.md)
- [Performance measurements](docs/PERFORMANCE.md)
- [Decisions and development milestones](docs/ROADMAP.md)

## Verify

```powershell
./tools/test.ps1 -Godot 'C:\path\to\Godot_v4.7.2-stable_win64_console.exe'
```

The tests cover recruitment and labor, resources, interrupted convoy conservation, ammunition, reload, casualty persistence, malformed saves, deterministic continuation, scene integration and save/load after state changes.

```powershell
# CPU simulation only:
godot --headless --path prototype --script res://tests/benchmark_battle.gd
# Actual renderer benchmark; use a desktop session:
godot --path prototype --script res://tests/benchmark_render.gd
```

## Export Windows

The export preset uses workspace-local Windows templates. From the repository directory:

```powershell
python tools/fetch_windows_template.py --destination ../godot-templates
New-Item -ItemType Directory -Force builds
godot --headless --path prototype --export-release 'Windows Desktop' ../builds/Revolutionary.exe
```

The template downloader uses the official Godot release and checks the release asset's SHA-256 when available. It does not install global tools. Godot runtime license notices must accompany distributed builds. No paid model calls, API secrets or external generation jobs are part of this repository.

