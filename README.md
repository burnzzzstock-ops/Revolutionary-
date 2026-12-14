# Revolutionary

**Play the Unreal 5.9 Windows build** with `Revolutionary.exe` or `Play 4K.cmd` on a 4K screen. Enter starts the story. Open a farm with **1**, then use **N** to hear the first petition. The arrow keys orbit and tilt the command camera. **F10** hides the desk and **Home** resets the camera. [Controls](production/Revolutionary/PLAY-WINDOWS.md) · [Build](production/Revolutionary/README.md) · [4K results](docs/PERFORMANCE.md).

**The village at work in Godot 0.6** brings named officers, working villagers and a two-horse supply wagon to Alder Brook. Press **V** to move workers between sites and **J** to inspect what the village repaired. The [integration decisions](docs/SLICE_DECISIONS.md) cover the founder, succession and regional travel. [Measured performance](docs/PERFORMANCE.md) covers the current 50-person crossing.

A single-player Revolutionary War game in development: build a colonial village into a city, lead a personal band of familiar people, and support trusted companions as they become independent leaders of the Revolution.

**Play version 0.6 in Godot 4.7.2.** Choose **Begin the story** for *The Return Fare*. Your son promised to pay a wagoner for the trip home. The council paid for the trip out. Keep a working farm, choose who gets paid, and find out who will still follow you at the bridge. Press **J** for your journal and **P** for your company. Read the [chapter guide](docs/PLAY.md).

At the defense journal, **Evacuate to ridge camp** opens *After the Crossing*. Account for what your people carried out, assign scarce labor, retake the bridge and decide whose house gets a roof before winter. Withdrawal offers a shorter recovery. Save before committing to the defense. A company with no survivors needs a reload.

This reference build includes 24 illustrated founding companions, six decisions, an independent command and a reply that can go against your wishes. The packaged Windows build uses twelve original Blender meshes. The [source kit](art/README.md) and [art importer](prototype/assets/README.md) reproduce the village. A fresh checkout uses procedural buildings until you generate the kit. The [Unreal project](production/Revolutionary/README.md) now contains the C++ chapter, village simulation and controller integration. The separate [Windows OpenGL preview](production/Revolutionary/Preview/README.md) runs this logic. The Win64 Unreal editor target compiled on 5.9.0 and in a separate 5.8.4 copy. The 5.9 chapter passed an in-memory test and the cooked Windows Development build produced native 4K gameplay frames. [Unreal controls and first steps](production/Revolutionary/PLAY-WINDOWS.md). See [verification and limitations](docs/VALIDATION.md) for the current engine status.

**Current design scope:** Manor Lords-like village and economic management is the main game. Battles take their personal stakes and posse atmosphere from The Patriot, with a Bannerlord-like band of at most **100 members** and a maximum major-battle target of **5,000 soldiers total across all factions**. Version 0.2 implements a named company, appointments, basic council policies and independent commissions. Generals recruit and report autonomously through campaign records; their armies are not yet visible in the world. Richer relationships, negotiation and family succession remain development targets.

The continuous Skyrim-like thirteen-colony world and seven starts remain the world direction. The current prototype provides a compressed continuous scaffold, not the completed historical landscape.

**Second build target:** [Spawn development project](https://www.spawn.co/@burnzzz0/game-2@dev). Its separate Spawn 7 implementation is live in the dev room at commit `138c6776d9dc758ac309df801c2349f639ca0b96`: clean compile, 20 actual gameplay checks and pure-rule conservation checks passed. It includes the basic village, named band, officer control, supplies, council choices, independent commissions and a 16-raider encounter. Public publication has not occurred. [Controls and exact boundaries](docs/SPAWN_STATUS.md).

## Play the prototype

Use Godot **4.7.2**. Open `prototype/project.godot` and press F6/F5, or on Windows run:

```powershell
./tools/run.ps1
# Or specify the engine:
./tools/run.ps1 -Godot 'C:\path\to\Godot_v4.7.2-stable_win64.exe'
```

For free play, choose one of seven starting villages. Build farms, timber yards, workshops, houses and supply depots. Recruit local townspeople or outside volunteers, observe the automatic supply wagon, and start a village defense. Lead the lieutenant or sergeant personally, or direct the militia from overhead.

Press **P** for Company & council. Inspect companions, appoint officers, set supply priority, make council decisions, or commission a loyal companion with six volunteers. Commissioned people leave the personal company and remain mobilized; local workers do not magically return to civilian jobs. You can suspend or resume each independent force's recruitment funding, but cannot issue it tactical orders.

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
| J | Chapter journal and current objective |
| V and Q / E | Manage work sites and turn the overhead camera |
| P | Company, council, appointments and independent commands |
| M | World overview, without teleporting |
| Home | Return camera to the village |
| F5 / F9 | Save / load campaign |

Extract the Windows ZIP completely and open Revolutionary.exe. The story and sandbox share one 0.6 slot with a previous-save backup. A missing 0.6 slot and backup allow resume from 0.5. Saving in 0.6 leaves the 0.5 file intact. Versions 0.2 and 0.3 share the same save slot and use schema 2. Saving from either replaces the slot. Older schema 1 saves are rejected. Saves normally live in Godot's per-user `app_userdata` directory. Test commands pass an explicit temporary save path.

## Implemented

- Seven selectable starts on one continuous **compressed terrain scaffold**, with no region-switch loading. Only the selected home village has detailed gameplay content.
- Farms, timber and arms production; construction costs; workforce changes; local and outside recruitment.
- Separate city stores, wagon cargo and army reserve. Route interruption preserves undelivered cargo. Soldiers receive actual cartridges from army reserve.
- Named founder, adult-son lieutenant and trusted sergeant, with persistent wounds and loyalty records. Dynasty mechanics are a later milestone.
- A personal company capped at 100 distinct members, stable identities, backgrounds, trades, traits, skills, loyalty and wounds. Casualties remain attached to the correct people.
- Lieutenant and sergeant appointments; independent commissions transfer a leader, six companions and real resources exactly once. Independent forces recruit using resources, send reports and have individual funding controls.
- Harvest protection, war levy and relief policies affect treasury, food, community support and companion loyalty differently. The council pauses time while open.
- Command movement, courier delays based on distance to troops, first-person officer movement/aim/fire, finite cartridges, 18-second reload, shared health, pause and slow motion.
- Formation-based simplified combat and casualties. The current targeting model approximates combat statistically; realistic ballistics, cover and full tactical AI are not complete.
- Save/load including city state, cargo, battle state, officers and pending orders; validated data before applying a save.
- Archived CPU simulation and GPU instancing stress tests for 15,000 primitive soldiers. These are technical history outside the current 5,000-total product scope, and do not establish full-game performance.

## Still to build

The full historical thirteen-colony landscape, terrain streaming, detailed cities and civilians, occupation/retreat/recapture, founder succession, richer relationships and political negotiation, visible autonomous armies and their tactical decision-making, formation selection/facing, authentic ballistics, artillery, cavalry, navigation around obstacles, finished art/animation/audio, and a complete historical/alternate-history campaign. The separately adapted Spawn implementation has its own verification status.

The prototype intentionally uses compressed geography and simple procedural forms. It establishes connected systems and testable limits rather than claiming a complete world or finished production art.

## Design and Google production handoff

- [Pinned production goal](docs/PINNED_GOAL.md)
- [Twenty-workstream ownership plan](docs/SWARM_PLAN.md)
- [Master game prompt](docs/MASTER_PROMPT.md)
- [Gemini Neon pinned goal](docs/GOOGLE_NEON_GOAL.md)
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
# Legacy technical stress test, outside current product battle scope:
godot --headless --path prototype --script res://tests/benchmark_battle.gd
# Archived scale-rendering test; use a desktop session:
godot --path prototype --script res://tests/benchmark_render.gd
```

## Export Windows

The export preset uses workspace-local Windows templates. From the repository directory:

```powershell
python tools/fetch_windows_template.py --destination ../godot-templates
New-Item -ItemType Directory -Force builds
godot --headless --path prototype --export-release 'Windows Desktop' ../builds/Revolutionary.exe
```

The template downloader uses the official Godot release and checks the release asset's SHA-256 when available. It does not install global tools. Godot runtime license notices must accompany distributed builds. The game requires no model login or external generation service. See [art credits](prototype/assets/README.md) for the illustrations created with Gemini Neon and Nano Banana.
