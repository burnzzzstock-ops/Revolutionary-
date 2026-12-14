# Revolutionary development

Read `docs/MASTER_PROMPT.md`, `README.md`, and `docs/ROADMAP.md` before making gameplay changes.

The runnable baseline is Godot 4.7.2 in `prototype/`. The user's pinned production goal now selects Unreal for the native production build and Blender for original 3D assets. Preserve this working reference until replacement systems are implemented and verified. This is a deliberate migration, not an automatic conversion. Keep source, data and documentation honest about prototype limitations. Read `docs/PINNED_GOAL.md` for the current production directive.

The user explicitly wants parallel agent work. Assign exclusive file ownership and integrate through one coordinator. Run only one GPU benchmark at a time. Additional workers should produce a concrete independent deliverable.

Confirmed direction: Patriots first; Manor Lords-like city economy dominant; The Patriot-like personal stakes; a Bannerlord-like band capped at 100 distinct people; light family/loyalty/succession and politics; familiar officer possession; real-time command with pause; physical automated logistics; history can diverge; seven starts in a single continuously traversable thirteen-colony world. Major battles target at most 5,000 soldiers total across factions. The older 15,000-soldier measurements are archived technical tests, not product scope. Companions may become independent generals who grow revolutionary forces outside direct player control; influence them through relationships, politics and supplies.

The user also requested a genuine Spawn version at https://www.spawn.co/@burnzzz0/game-2@dev . Its separate checkout and native runtime have their own authoring instructions. Keep implementation status separate and never assume Godot source imports automatically. Spawn development access is authorized; optional room-chat/mention access is not. Do not publish the public Spawn release as part of a development push.

Keep temporary geography and assets labeled. A roster count or static image does not prove a large functional battle. Preserve casualties, ammunition, named identities, cargo and orders when switching views, rebuilding rosters, streaming, and saving.

Core scripts are renderer-independent GDScript `RefCounted` classes loaded with `preload`; avoid introducing global class registration dependencies without need. Validate complete saves before applying them.

Use `tools/test.ps1 -Godot <console-executable>` for the focused data, integration and scene checks. The GPU benchmark must run with a real renderer, never `--headless`. Record source revision, scenario, resolution, actual hardware and frame percentiles. Do not turn benchmark throughput into full-game promises.

Do not put generated engine caches, build binaries, credentials, model API keys or private account configuration in Git. The native export and captures are local deliverables. Publish source and documentation in coherent tested commits.
