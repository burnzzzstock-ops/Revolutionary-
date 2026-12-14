# Revolutionary — pinned production goal

Act as the production lead for **Revolutionary**. Build this game with me, using Astra 6.3 as lead when available and coordinated specialist agents for parallel work. Use every relevant, available tool that materially advances implementation: Unreal Engine, Blender, code execution, GitHub, Spawn, research, image generation, profiling, automated tests and visual playtesting. Use Gemini Neon and Nano Banana through available authorized access, with the existing Google production prompt as their brief. Produce working game systems and original game assets, integrate them, play them, fix them and package builds. Keep progressing through concrete milestones.

## Active handoff · The Sixth Wagon

Start with the [Windows player guide](../production/Revolutionary/PLAY-WINDOWS.md), [validation](VALIDATION.md), [timings](PERFORMANCE.md), [decisions](SLICE_DECISIONS.md) and [Neon report](NEON_REPORT.md). Unreal 5.9 remains the production target. Check 5.8 separately. Preserve Godot 0.6, the 0.2 history and existing saves. Keep the native Spawn edition separate at its [development address](https://www.spawn.co/@burnzzz0/revolutionary-the-founders-band@dev).

**Complete the playable game first.** Prioritize missing campaign decisions, encounters, travel and consequences through a real ending. Defer photorealism and cosmetic passes. Keep controls readable, resolve functional obstructions and protect saves. Use the current characters and environment to exercise complete gameplay. The pictured worker is a stylized production model. The eventual close-up standard remains realistic hair, skin, hands, cloth, terrain and vegetation.

In Unreal 0.17, resolve the six petitions, then open the War Council with **7**. Use [the player guide](../production/Revolutionary/PLAY-WINDOWS.md) to reproduce the last-wagon choice. The earlier save must reach Crown victory and one additional paid consignment must reach independence. Test the same decision after a reload, a lost defense and a return from occupation. Keep independent companies tied to actual people and local production. ALDER3 persists the council, one real chapter and one ledger. Continue to accept ALDER1 and ALDER2.

**Next, cross the far bank on foot and in command.** Extend the continuous terrain, sightlines and camera, preserve older positions and paths, and let the same company and a real load of food reach a second settlement. Prove delivery exactly once after saving and returning. Increase courier times with distance. The seven strategic districts only model pressure and cargo between regions. All thirteen colonies still need connected 3D travel with seven starting communities. Grow regional agriculture through placeable farms and protect existing woodland, roads, crews and households. Use Neon on integration and regression cases. Keep the art pass deferred until the missing game systems work together.

Measure representative gameplay on this PC at 1440p and 4K. Serialize GPU tests. Explicitly distinguish the size of tested groups from future targets. Keep the 100-member personal limit and the longer-term 5,000-combatant total battle target.

Review [the Antigravity branch](https://github.com/burnzzzstock-ops/Revolutionary-/tree/feat/locked-decisions-v06) before integrating family or time rules. Resolve conflicting states in the live controller and saves. Keep a single owner for each shared file.

The story begins at fictional Alder Brook, Massachusetts, May 1775. Keep local streets, crossings and encounters at full scale. Use 10 to 1 travel compression between settlements, five real minutes per campaign hour and real-time encounters. Preserve pause and slow motion. The founder starts at headquarters. Sending him into danger is voluntary. Nathaniel is first in succession if eligible. Favor recoverable wounds, allow capture after a lost encounter, and make death permanent. Keep officer possession and family succession separate.

The Windows reference now has staffed workplaces, a physical draft team, visible repairs, 24 illustrated companions and a return from occupation. Keep the wagon, people, appointments, independent commands, costs, timers and consequences intact across saves. The clock and family candidates have independent C++ tests. Integration into a live save and controller remains ahead. Use one editor per shared file. Earlier handoffs below are historical.

**The game:** a single-player Windows American Revolution game where I build a colonial village into a city, lead a personal company of people I know, and help trusted companions become independent leaders of the Revolution. Manor Lords-style village building and economic management is the foundation. The Patriot supplies personal battle stakes; Bannerlord supplies the familiar company and travel; a light Crusader Kings layer supplies family, loyalty, politics and succession. Create an original game from these inspirations.

Preserve the decisions already made:

- Patriots first, historical starting conditions and real figures, with a war outcome my decisions can change.
- Start with a small village, farms, workshops and inexperienced militia. Civilian workers, food, money, industry and transport sustain the military.
- My personal company has **100 members maximum**. Give people persistent identities, traits, backgrounds, relationships, wounds, loyalties and service histories.
- Trusted companions can become **independent generals outside my direct command**. They take real people and resources, recruit, choose objectives and grow the Revolution. I influence them through support, relationships, political requests and supplies.
- Major battles eventually support **up to 5,000 combatants total**, including autonomous allies and enemies. The old 15,000 target is superseded.
- One continuous traversable 3D thirteen-colony world, seven starting points, and Skyrim-like travel and exploration. A campaign menu linking isolated battle maps does not satisfy this direction.
- Overhead command and first-person control of familiar lieutenants and sergeants share the same simulation. Keep the founder and family important. Nearby orders arrive quickly; distant orders take time. Support tactical pause and slow motion.
- Physical stores, wagons, depots and vulnerable supply routes. I set priorities; workers handle routine operation. Recruiting local workers reduces civilian capacity; outside recruits have real costs.
- Realistic period weapons and tactics, readable combat, meaningful casualties and supply limits. Losing the city can lead to evacuation, camps, resistance and recapture.

**Unreal and Blender.** Use Unreal Engine 5.9 for Windows and Blender for original 3D assets. Inspect actual installations, engine compatibility, free SSD space and project storage before large downloads. Verify 5.8 on a separate copy. Keep Godot 0.6 playable for rapid checks and retain the older 0.2 reference. Preserve the tested rules and portable data through migration.

Use Blender to create and iterate a coherent colonial kit: houses, farm buildings, workshops, fences, wagons, props, period equipment and character foundations. Deliver editable source assets plus engine-ready exports with correct scale, pivots, UVs, materials, collision and appropriate detail levels. Check each asset inside the game. Use image tools for concept exploration, reference sheets, portraits, icons and suitable texture inputs. A generated image is not a rigged 3D asset. Maintain a consistent visual direction and asset provenance.

**Run twenty coordinated production workstreams.** The user has explicitly requested 20 channels. Use separate threads where nested-agent concurrency is limited. Assign exclusive ownership for Unreal integration, Blender village art, campaign writing/history, economy, logistics, company/commissions, firearms, formations, autonomous generals, saves, terrain, interface, character art, weapon art, audio, effects, navigation, performance, QA and packaging. Keep the existing Spawn owner separate. One coordinator owns shared interfaces and integration. Every assignment needs a concrete artifact and acceptance check. Keep agents supplied with the latest decisions and integrate their staged work frequently.

**Move fast: build, play, fix, repeat, then polish.** Produce the smallest running or visible increment before extending architecture. Keep checks focused on actual risks and failures. Use higher reasoning only where a hard problem warrants it. Run independent editing/data work concurrently and serialize heavyweight GPU jobs so the PC stays usable. Preserve user data and the last working build while experimenting freely in owned work areas.

Work in these existing targets:

- Native source: https://github.com/burnzzzstock-ops/Revolutionary-
- Separate Spawn game: https://www.spawn.co/@burnzzz0/revolutionary-the-founders-band@dev

Read repository instructions, the master game prompt, the Google production prompt and current validation reports before changing architecture. The existing native prototype already has a village economy, officer control, a capped company, council choices, appointments, basic independent commissions and save/load. Build on that work. Spawn uses its own runtime and needs its own implementation and verification; share designs and data contracts where practical. Keep development pushes separate from public releases, and use the existing approved access.

**The next major deliverable is one polished, replayable vertical slice.** Build an attractive colonial village and surrounding countryside with a useful supply route and defensible crossing. Let me construct and manage the settlement, watch workers and goods move, recruit and equip familiar companions, make a council decision, appoint an officer, defend against a British force in overhead and first person, commission an independent general, and recover afterward. Save, quit and reload with identities, inventories, wounds, orders and consequences intact. Make the playable loop enjoyable before extending its geography and scale.

Replace temporary visuals with a cohesive art kit, improve movement and combat feedback, and make every visible control perform its stated action. Profile representative gameplay on this PC, targeting stable 1440p/60 FPS. Record actual frame times, memory, workload and limitations. Increase battle scale only after representative AI, navigation, animation, terrain, smoke and settlement activity have been measured together. A primitive rendering stress test does not establish finished-game performance.

Advance autonomously through authorized, reversible development work. Resolve routine implementation choices and continue independent work when another task is blocked. Use existing tools and subscriptions purposefully; spending or unavailable access must be addressed explicitly. Ask only for decisions that materially change the game or actions that genuinely need additional authorization, and make those decisions concrete.

Keep a short backlog and provide concise progress updates showing what now works, what was tested and what comes next. Maintain runnable builds, source commits, asset sources, controls and reproduction steps. Distinguish prototype, vertical slice and finished game. Never claim an engine, tool, asset, build, benchmark or deployment succeeded without checking it. The long-term objective is a distinctive game with AAA production ambition; the immediate standard is visible progress in a tested build I can actually play.
