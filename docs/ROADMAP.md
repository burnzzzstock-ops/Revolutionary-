# Decisions and development milestones

## Current milestone

[Version 0.6](PLAY.md) links work sites, visible supplies and people, the defense, the retreat and four repair outcomes. The C++ preview includes the return from camp. The Unreal 5.9 Windows package runs the chapter with the imported Blender village and animated cast. The [integration decisions](SLICE_DECISIONS.md) define the next behavior.

1. Bring the tested workforce and convoy behavior to the rendered Unreal village. Compare the same choices and spent stores across the hosts.
2. Wire the clock and family candidates into an explicitly versioned save. Test an absent heir, a rescue and a council regency.
3. Test navigation in the occupied village and along one continuous road connecting two settlements. Measure the full scene again before increasing soldier counts.

## Confirmed by the creator

- Single-player Windows first; Patriots first; historical people and starting conditions with a war outcome the player can change.
- City management is the main game. Production, people, finances, equipment and supply sustain the army.
- Manor Lords remains the primary village/economy inspiration. The Patriot supplies the desired personal battle tone, and a Bannerlord-like band gives the player a growing posse of distinct people. Relationships, loyalties, politics, and light family succession connect these systems.
- Small village start: farms, workshops and inexperienced militia.
- Seven starting locations on the thirteen-colony world. The initial proposed locations span Massachusetts, the Hudson Valley, Pennsylvania, Virginia, North Carolina, South Carolina and Georgia.
- A single continuous 3D world with Skyrim-like exploration and travel. The map is an overview; disconnected regional instances would not meet this requirement.
- Overhead command and first-person control of named lieutenants/sergeants. The founder is an important general, with light family, loyalty, appointment and succession elements; Manor Lords remains the dominant inspiration.
- The player's personal band is capped at 100 members. Major battles have a maximum design target of 5,000 soldiers total across all factions; this replaces the earlier 15,000-plus product ambition.
- Trusted companions may be released or commissioned as independent generals. They recruit and grow revolutionary forces outside direct player control. Support their initiatives through relationships, politics, requests, and supplies rather than remote tactical orders.
- Local and outside recruitment; physical stores, depots and wagons; player-set routes and priorities with automated operation.
- Quick nearby orders and delayed distant orders within the player's personal command; pause and slow motion. Independent generals' armies do not become directly commandable through this system.
- Realistic period combat is the target in both views, with personal stakes and familiar companions.
- Losing a city permits retreat, a camp, resistance, supply raids and recapture.
- Parallel implementation and a researched Google Neon/Nano Banana production handoff.
- Two build targets: the runnable native Godot repository and the separately adapted Spawn project at https://www.spawn.co/@burnzzz0/game-2@dev . The existing Spawn editor connection and clean starter checkout are verified; a native Spawn 7 adaptation is in progress. Do not assume Godot import or standalone Spawn export.

## Milestone 0.1 — connected mechanics prototype

Implemented: seven-start selection, a continuous compressed terrain shell, one active home settlement, production and construction, local/outside recruiting, real wagon inventories, troop ammunition from military stores, command movement and courier delay, officer control, shared wounds/ammunition, basic fighting, save/load and native Windows packaging.

The founder and officers are fictional placeholders. Their relationships are records, not a finished dynasty system. Buildings use a small procedural kit. There is no completed civilian animation, obstacle navigation, real-world landscape, authentic ballistics or historical campaign yet. The defense loss screen identifies occupation recovery as unfinished.

The prior 15,000-soldier runs remain archived technical stress tests, not the current gameplay scale.

## Milestone 0.2 — company, council and commissions (implemented)

The Company & council panel supports a roster capped at 100, distinct identities and histories, officer appointments, three council policies, wagon priorities and independent commissions. A commission transfers the leader and six volunteers with real resources. Local people remain mobilized, their wounds and identities persist, and they leave direct control. Independent forces recruit, make patrol choices and send reports. The player can suspend or resume their recruitment funding.

This is an initial campaign simulation. Independent armies are records, not visible forces moving and fighting in the world. Richer personal relationships, negotiation and autonomous tactical command remain unfinished. Save schema 2 rejects older prototype saves. The Windows release and its commission/reload smoke passed; see `VALIDATION.md`.

## Next — stronger playable battle and town

1. Selectable formations, facing, hold/fire/retreat orders and morale-driven routing.
2. Terrain-aware movement, fences/buildings as obstacles, line of sight and cover.
3. Reload/aim/weapon animation, sound, smoke and period ballistic research.
4. Visible worker routines, construction progress, road placement and city-management priorities.
5. Depot resupply in the field and escort behavior; keep supply conservation tests.

## Milestone 0.3 — loss, recovery and personal continuity

1. City occupation, evacuation with limited cargo, camps and recapture.
2. Companions' service histories, relationships, loyalties, political connections, appointments, wounds and capture.
3. Decide founder exposure and succession; keep family management light.
4. Persistent settlements and supply routes away from the active camera.
5. Expand the working independent commissions into visible forces with persistent world routes, supply needs, strategic goals and autonomous battles. Preserve the existing identity, resource and authority boundaries.
6. Verify that requests for allied support are autonomous decisions rather than guaranteed remote orders; keep the personal band separate from independent forces in state and UI.

## Milestone 0.4 — world and historical content

1. Establish geographic compression and travel pacing for the continuous world.
2. Research and author the seven starting villages and neighboring campaign terrain.
3. Streaming, persistent roads/rivers, regional resources and wider-war state.
4. Historical events that can diverge through play, with explicit victory conditions.
5. Decide whether naval play is strategic support or directly commanded combat.

## Production engine gate

Use Godot for rapid checks. Unreal 5.9 is the Windows production target. Build 5.8 in isolation. Evaluate every new workforce or convoy feature with both camera scales and preserve the last working package.

## Spawn adaptation gate

The [Spawn development project](https://www.spawn.co/@burnzzz0/game-2@dev) has an existing approved editor connection and verified clean starter. Its owner agent has read the Spawn 7 reference and applicable guides. Implement with the native typed-property JavaScript runtime and built-in player persistence, then verify its dev push and playable result. Preserve the native Godot build and report the two targets separately. A public Spawn release is a separate action from updating the dev room. Room-chat and mention access has not been granted.

## Performance gate

Use two product budgets: at most 100 members in the direct personal band, and a maximum target of 5,000 soldiers total across factions in a major battle. The archived 15,000-soldier CPU/GPU runs use deliberately simple formation simulation and primitive geometry and are outside current product scope. Add representative animation, terrain, navigation, smoke, city activity, companion behavior, autonomous allied command, and first-person transitions before claiming the 1440p/60 FPS gameplay goal. See `PERFORMANCE.md` for historical test conditions and limits.

## Questions still genuinely open

Exact village sites; travel-time compression; starting year and seasonal clock; founder customization/exposure/succession; companion capture/permanent death policy; family responsibilities; political negotiation and independent-general appointment details; naval scope. These should refine working systems, not reopen the continuous world, city-first direction, personal-band cap, revised battle size, or independent commanders' autonomy.
