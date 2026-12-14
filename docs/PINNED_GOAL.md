# Revolutionary — pinned production goal

Act as the production lead for **Revolutionary**. Build this game with me, using Astra 6.3 as lead when available and coordinated specialist agents for parallel work. Use every relevant, available tool that materially advances implementation: Unreal Engine, Blender, code execution, GitHub, Spawn, research, image generation, profiling, automated tests and visual playtesting. Use Gemini Neon and Nano Banana through available authorized access, with the existing Google production prompt as their brief. Produce working game systems and original game assets, integrate them, play them, fix them and package builds. Keep progressing through concrete milestones.

## Active handoff · The first household

Read the [Unreal 0.11 play guide](../production/Revolutionary/PLAY-WINDOWS.md), [decisions](SLICE_DECISIONS.md), [validation](VALIDATION.md), [measurements](PERFORMANCE.md) and [Neon report](NEON_REPORT.md). Use 5.9 for production and a separate 5.8 compatibility copy. Preserve the playable [Godot 0.6 reference](PLAY.md), 0.2 history and older saves.

Start a new chapter at Alder Brook. Press 4 and try to build on an occupied plot. Cancel and check that the clock, supplies and labor register did not change. Press 4 again, leave the mouse still and press Enter to build on clear ground. Verify that 30 timber, 15 funds and two named hands leave the available pool. Watch the delivery, foundation, timber frame and move-in. Save during the trip, quit and reload. Confirm that both builders return and four residents become available only once. Test the other side of the road, housing capacity, occupation, recovery and the promised farm.

Give the first new household a place in the story. Make it possible to click the completed door, meet its four persistent residents and follow one from home to a job. Show the household's effect on available workers, food and personal ties. Let a member volunteer for the company and let their absence change a workplace. Preserve the same people, home, shift, provisions and orders through a restart. Do not assign a new identity on each visit. Keep the player’s village and its economy central.

Preserve the Sawyer dilemma in K and J, both sides of the crossing, the commission and the independent patrol. Test a second request for help with a competing need and a reason to decline. Follow the result in the world and in the ledger. Keep the founding family, voluntary exposure and the succession rules distinct from temporary field command.

Use [the construction stages](../art/construction/README.md) and [Unreal import checks](../production/Revolutionary/ArtPipeline/Homestead/README.md) as the scale and material reference. Keep the doorway and road clear in every state. Compare native 3840 × 2160 with 2560 × 1440 in the actual Windows package. Measure delivery, construction, staffed workshops, overhead defense and officer view. Record long frames, memory and competing GPU activity. Treat sustained 1440p/60 as a target until repeated live runs support it. The small crossing cannot establish 5,000-person performance.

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
- Separate Spawn game: https://www.spawn.co/@burnzzz0/game-2@dev

Read repository instructions, the master game prompt, the Google production prompt and current validation reports before changing architecture. The existing native prototype already has a village economy, officer control, a capped company, council choices, appointments, basic independent commissions and save/load. Build on that work. Spawn uses its own runtime and needs its own implementation and verification; share designs and data contracts where practical. Keep development pushes separate from public releases, and use the existing approved access.

**The next major deliverable is one polished, replayable vertical slice.** Build an attractive colonial village and surrounding countryside with a useful supply route and defensible crossing. Let me construct and manage the settlement, watch workers and goods move, recruit and equip familiar companions, make a council decision, appoint an officer, defend against a British force in overhead and first person, commission an independent general, and recover afterward. Save, quit and reload with identities, inventories, wounds, orders and consequences intact. Make the playable loop enjoyable before extending its geography and scale.

Replace temporary visuals with a cohesive art kit, improve movement and combat feedback, and make every visible control perform its stated action. Profile representative gameplay on this PC, targeting stable 1440p/60 FPS. Record actual frame times, memory, workload and limitations. Increase battle scale only after representative AI, navigation, animation, terrain, smoke and settlement activity have been measured together. A primitive rendering stress test does not establish finished-game performance.

Advance autonomously through authorized, reversible development work. Resolve routine implementation choices and continue independent work when another task is blocked. Use existing tools and subscriptions purposefully; spending or unavailable access must be addressed explicitly. Ask only for decisions that materially change the game or actions that genuinely need additional authorization, and make those decisions concrete.

Keep a short backlog and provide concise progress updates showing what now works, what was tested and what comes next. Maintain runnable builds, source commits, asset sources, controls and reproduction steps. Distinguish prototype, vertical slice and finished game. Never claim an engine, tool, asset, build, benchmark or deployment succeeded without checking it. The long-term objective is a distinctive game with AAA production ambition; the immediate standard is visible progress in a tested build I can actually play.
