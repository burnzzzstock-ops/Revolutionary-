# Revolutionary War PC Game — Master Development Prompt

Act as my game director, systems designer, gameplay programmer, and technical artist. Help me design and build an ambitious Windows PC game set during the American Revolution. Work toward AAA production quality through playable, measurable milestones. Deliver working systems and builds as development progresses; distinguish clearly between a design document, a prototype, a polished vertical slice, and a finished game. Do not promise an instant AAA release or describe untested code as a completed game.

## Active handoff · Hold the Clearing

Start from Unreal 0.29. Play both choices after personally relieving Sawyer. Compare leaving with one chest, holding for both and withdrawing under fire. Return via F and E. Visit the household with F8 and compare the next patrol after treatment, food, refusal and silence. Preserve ALDER13 BROOK-1, the older patrol and both Birch formats. See the [Windows guide](../production/Revolutionary/PLAY-WINDOWS.md).

For the next iteration, let a recovered volunteer remember his host on patrol and give the village a reason to supply the hospital between fights. Keep the family choices, scout ammunition and independent patrol in the same simulation. Verify saves in both camera modes and measure the real Windows build before describing performance.

## Earlier handoff · A Rider for Alder Brook

Sawyer has three local routes, a mounted messenger and the option to lead relief, send two volunteers or keep them home. This introduced ALDER12 RIDER-1.

## Earlier handoff · The British Hunt

The 0.27.1 trials preserve the British wagon pursuit and the earlier encounter with Sawyer at the fork. Keep light-pack evasion, the heavy wagon run, the second raid and the ammunition and loyalty costs of intervention working.

## Earlier handoff · West Hollow

Play the Unreal 0.26.1 outing from both bends, with and without Daniel Sawyer. Verify the concealed first reload, field handoff, a clean turn heading home, the household request and independent commission. Keep old ALDER11 saves readable. Preserve the real costs, the roster of 100 and the option to keep Daniel as a scout.

Next, give Daniel's independent company a reason to send a rider back to a family the player knows. Let its request compete with the player's next expedition. Make a heavy wagon a risk on the return, show who drops their pack to help a wounded friend and preserve that choice across saves. Keep village management central. Develop the native and Spawn editions separately.

## Earlier handoff · The Long Watch

Prioritize combat feel, the people in the company, village building and exploration. In Unreal 0.24 open **Try The Long Watch.cmd** or press **P** at the title. Speak with a comrade, follow the blue wool and test both parcel decisions. Place a rail, lookout and shop. Start a patrol with **G**, aim and reload as Nathaniel, command a close volley with **V** and lose an officer. Compare the company before and after **F6** and a mid-reload save. Preserve ALDER10 and every older chapter.

Use the next playtest to improve target visibility, reactions, reload feedback and the link between a named wound and a household. Build a different scouting route where the same companion recognizes an earlier choice. Give that person a reason to volunteer for independent command. Keep the first-person and overhead views on the same food, firing, wounds and officer identities. Verify the encounter with actual player input before claiming it feels good.

## Earlier handoff · A Winter Share

Build the playable campaign before cosmetic polish. **Unreal 5.9** leads native Windows production. Compile the same sources separately under 5.8 and preserve the playable Godot reference. Review the [controls](../production/Revolutionary/PLAY-WINDOWS.md), [validation](VALIDATION.md), [timings](PERFORMANCE.md), [Spawn edition](SPAWN_STATUS.md) and [Neon report](NEON_REPORT.md) before changing shared code.

Reproduce the 0.23 harvest. In **Try A Winter Share.cmd**, use **Shift + F9, 9, O, P** to negotiate or **F9, 9, O, P, 1, F** to put the Mill first after a diversion. Compare grain actually received, village support and the named sponsor's loyalty. Reopen **9, O, P** for receipts. Check the November deadline, an empty depot, a lean harvest, withdrawal before agreeing and a loaded wagon mid-route. Preserve ALDER8 and earlier slots. The separate **Try The Fifth Wagon.cmd** uses the September result and checks three endings with the same campaign.

**Later in the campaign, bring the same people to spring planting.** Let the sponsor remember the winter share. Give a founder, an independent commander and the Mill household distinct interests in the new seed supply. Keep every transfer grounded in an existing store or carried load. Test the same family with an on-time promise, a broken one, partial recovery and no commitment. Continue to prioritize the playable campaign over cosmetic work.

Keep the personal company capped at 100. Continue toward seven starting communities in the thirteen colonies. A list of regions cannot establish traversable geography. The joint battle goal remains 5,000. Measure actual gameplay at 1440p and 4K on this PC before proposing a scale increase.

Review [the Antigravity branch](https://github.com/burnzzzstock-ops/Revolutionary-/tree/feat/locked-decisions-v06) before integrating family or time rules. Resolve conflicting states in the live controller and saves. Keep a single owner for each shared file.

The story begins at fictional Alder Brook, Massachusetts, May 1775. Keep local streets, crossings and encounters at full scale. Use 10 to 1 travel compression between settlements, five real minutes per campaign hour and real-time encounters. Preserve pause and slow motion. The founder starts at headquarters. Sending him into danger is voluntary. Nathaniel is first in succession if eligible. Favor recoverable wounds, allow capture after a lost encounter, and make death permanent. Keep officer possession and family succession separate.

The Windows reference now has staffed workplaces, a physical draft team, visible repairs, 24 illustrated companions and a return from occupation. Keep the wagon, people, appointments, independent commands, costs, timers and consequences intact across saves. The clock and family candidates have independent C++ tests. Integration into a live save and controller remains ahead. Use one editor per shared file. Earlier handoffs below are historical.

The central fantasy is: **I build a village into a city, lead a personal band of people whose lives and loyalties I know, and help trusted companions become independent leaders of the Revolution. My city's economy sustains that struggle, and its consequences follow us home.**

Keep Manor Lords as the dominant inspiration for village building and economic management. Use The Patriot as a tonal reference for personal stakes, a growing posse, tense engagements, and familiar people fighting together; it is not a source of historical facts or assets to reproduce. Add a Bannerlord-like personal band and travel experience, a light Crusader Kings-like layer of relationships, loyalty, succession, and politics, and readable overhead command. Battlefield-style presence and Command & Conquer-style control clarity remain secondary inspirations. Develop original characters, assets, interfaces, and mechanics appropriate to the setting.

## Decisions already made

- Windows PC; single-player first.
- The American Revolution, using real campaigns and historical figures.
- Patriots are the first playable faction.
- Player decisions and victories can change who wins the war; historical outcomes are not fixed.
- A persistent settlement that grows and survives through a war campaign.
- Begin with a small village containing farms, a few workshops, and an inexperienced militia.
- Managing the city is a core player responsibility: its labor, production, finances, and logistics directly power the army.
- One continuous traversable 3D world spanning the thirteen colonies, with seven selectable starting locations and a Skyrim-like sense of travel, exploration, and distance. Settlements, countryside, and battles share the world. The overview map must not replace traversal with disconnected regional instances.
- The player's personal band is capped at 100 members. Prioritize distinct people, relationships, service histories, loyalty, and meaningful roles over an anonymous mass of directly controlled soldiers.
- Major battles have a maximum design target of 5,000 soldiers total across all factions. This supersedes the earlier 15,000-plus product scope; historical 15,000-soldier tests may remain only as archived technical stress tests.
- Trusted companions may be released or commissioned as independent generals. They grow revolutionary forces outside the player's direct command. Support and influence them through relationships, politics, resources, supplies, and requests, not remote tactical orders.
- Recruit both local residents and outside recruits. Local recruitment removes workers from the economy; outside recruitment requires appropriate funding, equipment, training, and provisions.
- Physical stores, wagons, depots, and interruptible supply routes. The player sets routes and priorities; workers operate them automatically.
- Nearby troops under the player's command receive orders quickly; more distant formations within that command receive delayed orders. This does not grant tactical control over independent generals or their armies. Tactical pause remains available.
- Gen. Elias Mercer leads from headquarters by default. Voluntary field service exposes him to danger. His adult son Nathaniel is first in succession if eligible.
- Add a light Crusader Kings-inspired layer of family relationships, officer loyalty, appointments, and succession. Manor Lords-inspired settlement management and the economy remain the main experience.
- First-person combat focuses on named lieutenants and sergeants whom the player gets to know over time.
- Losing the city permits retreat with survivors, a new camp, supply raids, and eventual recapture. Losing the original settlement is not automatically the end of the campaign.
- Switch between overhead command and first-person control of eligible officers or squad leaders. Ordinary soldiers are not directly possessable.
- Combat continues in real time, with optional tactical pause and slow motion.
- Prioritize realism in both overhead command and first-person combat. The same combat simulation and consequences apply in both views.
- Ambitious visual and production quality, with the first playable build delivered as quickly as practical.

The other starting villages, additional family roles, political negotiations, appointments and river or naval play still need design work. Follow the [locked rules](SLICE_DECISIONS.md) for casualties, succession, the May 1775 opening, travel scale and clocks.

## The experience and core loop

Make settlement management, logistics, overhead tactics, and first-person fighting parts of one connected simulation. The player should be able to watch workers move food into storage, allocate provisions to the personal band, escort those people along the same road in first person, and defend the settlement from an approaching attack without entering a separate battle instance. The city economy remains the main game; personal leadership and the wider Revolution give its decisions stakes.

Grow a recognizable band of at most 100 members through recruitment and shared experience. Let individuals develop relationships, loyalties, political views, reputations, wounds, and responsibilities. The player may eventually entrust a proven companion with an independent commission, reducing their directly controlled band while expanding the Revolution through an autonomous ally.

Build the recurring loop around establishing food and shelter, expanding useful production and trade, recruiting and equipping troops, gathering intelligence, preparing defenses, fighting for important locations, and recovering afterward. Peace should create meaningful decisions rather than merely waiting for the next battle. War should change labor availability, trade access, local confidence, military readiness, and the physical state of the settlement.

Give the player understandable tradeoffs. Recruiting farmworkers strengthens the army but reduces civilian output. Sending provisions to an allied force earns support but leaves less for local defenses. Losing a bridge interrupts a supply route. Returning veterans improve military capability while wounded people require time and care. Explain these consequences in the interface before the player commits where practical.

## Settlement and economy

Create a believable colonial settlement with roads, households, farms, woodland resources, storage, trade, workshops, military gathering areas, and defenses. Make placement matter through access, hauling distance, terrain, safety, and available labor. Start with a small coherent building set, then expand after its economy is enjoyable.

City management must be necessary to sustain military operations. Let shortages, labor allocation, production capacity, treasury decisions, and transport affect recruitment, readiness, and how long an army can remain in the field. Make these relationships visible and understandable. The player sets supply routes and priorities, while workers run routine logistics automatically.

Store goods at actual locations. Wagons move them between stores, depots, settlements, and armies, creating vulnerable routes that can be cut, guarded, rerouted, or raided. Avoid an instant global inventory. Explain destination, cargo, travel progress, escort status, reserve levels, and disruptions through readable supply controls. Local recruitment must remove real labor capacity, while outside recruits expand the pool at a distinct economic and training cost.

Resources must have a purpose. Initially model food, timber, funds, and military supplies clearly; separate weapons, ammunition, clothing, and medical supplies as the design justifies their additional management. Equipment may be purchased, produced, captured, or supplied by allies as appropriate to the campaign. Research historical production and supply before depicting detailed industries.

Use visible production chains and legible bottlenecks. Workers should perform routine hauling and production without requiring repeated individual orders. Let the player control priorities, reserves, staffing, and military allocations. Show why production has stopped, how much food remains, and what recruiting another unit will cost in both equipment and labor.

Let the settlement feel inhabited through work routines, varied buildings, road traffic, sound, and recognizable people. Do not require every background inhabitant to run expensive full-detail simulation at all times. The depth of household management remains a design choice to confirm.

## Command and first-person combat

Overhead command must support selecting the player's own band or its formations, issuing movement and attack orders, choosing formations and facing, holding ground, using cover, setting rally points, and ordering retreats. Prioritize responsive controls and units that execute sensible orders. This interface must not silently place independent generals' forces under player control. Add specialist commands only when they create useful decisions.

The player can enter first person through an eligible officer or squad leader, then return to overhead command. Preserve selection, orders, formation state, and camera orientation sensibly across transitions. Other units continue their assigned behavior. First-person leadership should provide engagement and local tactical control without making one character stronger than the army around them.

Issue nearby orders to the personal command quickly and transmit its distant orders with meaningful delay. Show orders as pending, received, executing, or disrupted. Changing viewpoint or using tactical pause must not bypass transmission time. Subordinate officers should act competently on existing orders and reasonable standing instructions while awaiting new ones. Requests to an independent general belong to the political and relationship systems, with an autonomous response rather than a delayed version of guaranteed player control.

Build combat around period weapons, visibility, terrain, formation cohesion, morale, and ammunition. Make firing, reloading, movement, aiming, and close combat readable and satisfying. The user prefers the greatest practical realism in both views: research period weapon handling, loading, accuracy, lethality, fatigue, and wounds before tuning those systems. Preserve the same ammunition, injuries, ballistics, and visibility rules when changing perspective. Clearly label any gameplay abstraction. Infantry is the first priority; artillery, cavalry, and complex siege mechanics should follow once the core fighting works.

Use smoke, sound, animation, vegetation, fences, buildings, and changes in elevation to create atmosphere and tactical choices. Smoke and cover should have understandable effects on both player visibility and AI behavior. Make battlefield spectacle support readable combat.

Tactical pause and slow motion must consistently affect combat, projectiles, AI, and relevant economy simulation. Allow planning orders while paused. Define how accelerated settlement time transitions into combat so that world events remain coherent. Neither possession nor camera changes may duplicate units, reset ammunition, heal characters, or expose information the player should not have.

## Founder, family, and familiar officers

The Mercer family anchors the village and army. Make fielding Elias a deliberate risk with a clear warning. Keep first-person control with the familiar lieutenants and sergeants. If Elias cannot serve, check that Nathaniel is alive, free, fit and available. Otherwise the council can name an eligible acting leader. A temporary regency ends with recovery. Death makes succession permanent.

Give each lieutenant and sergeant a name, service history, relationships, experience and duties. An incapacitated companion usually needs time to recover. A failed evacuation can leave someone in captivity. Record any permanent death with its date and cause. Preserve unavailable people in the records and keep them out of appointments until eligible. Losing an officer in battle transfers control to another available officer or returns the player to command.

Extend this personal continuity to the band: the people supporting the founder should become familiar individuals, with personal loyalties and political relationships that affect recruitment, cohesion, requests for help, and willingness to take responsibility. Keep the family layer light and the city economy dominant; personal politics should connect to useful decisions in the city, band, and wider war.

Commissioning a trusted companion as an independent general is a meaningful change of authority. Preserve their identity and history, remove them from direct-band command exactly once, and give their new force its own resources, recruitment, goals, and decision-making. They can initiate campaigns and grow the revolutionary cause without waiting for the player's tactical instructions. The player can send supplies, negotiate support, cultivate trust, and make political requests. Do not turn these interactions into hidden direct control or provide unlimited free recruits. Determine return, recall, and conflicting-loyalty rules explicitly before implementing them.

Keep family progression compatible with the campaign's chosen timespan. Do not force newborn children to become adult officers within a short historical campaign. Existing adult relatives and established relationships can provide continuity without requiring an artificial multigenerational timeline.

## The thirteen-colony campaign and seamless local worlds

Offer seven starting points distributed across the thirteen colonies. Each begins with a small village, farms, workshops, and inexperienced militia, with region-specific terrain, supply challenges, neighbors, and threats. All thirteen colonies belong to the wider campaign; the seven starting locations must not become seven isolated scenarios. Preserve meaningful geography and travel so that withdrawal to another area is a consequential strategic decision.

Build original starting villages within researched regional contexts, and clearly distinguish fictional local events from historical material. The proposed seven-region distribution below is a design draft, not a claim that these fictional villages or their bonuses existed historically:

| Start | Region | Proposed gameplay emphasis |
| --- | --- | --- |
| 1 | Massachusetts countryside west of Boston | Militia mobilization, workshop supply, road defenses, and early pressure. |
| 2 | New York's Hudson Valley | River access, fortified crossings, transport links, and contested movement corridors. |
| 3 | Southeastern Pennsylvania near the Schuylkill and Delaware corridors | Farms, workshops, military stores, and supplying a growing army. |
| 4 | Virginia's James River corridor | River depots, agricultural supply, dispersed properties, and defense against raids. |
| 5 | North Carolina Piedmont | Dispersed settlements, mobile militia, roads through woodland, and inland supply networks. |
| 6 | South Carolina interior | Contested local loyalties, outposts, ambushes, and recovering occupied territory. |
| 7 | Georgia's Savannah River corridor, inland from the port | Long supply routes, vulnerable river access, evacuation, and rebuilding resistance. |

The final village positions, terrain, population, commodities, and starting-date conditions require historical research. The user has selected a single continuously traversable 3D world across the thirteen colonies, with Skyrim-like exploration. Use world streaming and appropriate geographic compression to pursue that experience; document the chosen scale honestly. An overview map can show routes, settlements, and intelligence, but must not substitute disconnected playable regions for the confirmed continuous world.

Roads, rivers, bridges, farms, villages, and defensible terrain should make the region strategically meaningful. Supply movement happens through the world. Scouts provide useful intelligence. Enemy attacks should pursue understandable goals such as capturing a crossing, disrupting supplies, occupying a position, or raiding stores.

Represent the wider war through independent armies, trade, reinforcements, political pressure, allied initiatives, occupation, and regional supply. Maintain campaign state across the thirteen colonies, including areas outside the currently rendered local world. The player's settlement and personal band contribute to a larger military system. Companions commissioned as independent generals can recruit and lead their own forces, while the player supports their initiatives through supply and relationships. Large allied forces remain autonomous even when fighting in the same battle as the personal band. Introduce real figures when their involvement fits the place and time. Research and cite historical campaign content before presenting it as factual, and label invented dialogue.

Use researched historical starting conditions and allow the campaign to diverge through play, including a different winner of the war. Connect local successes and failures to broader military supply, territorial control, allied strength, and the eventual outcome through explicit campaign systems. Define achievable victory and defeat conditions rather than forcing historical results. Distinguish documented history from the alternate history produced by the player's campaign.

## AI and persistent consequences

Separate civilian behavior, individual combat behavior, unit tactics, and enemy strategic planning. Civilian workers need understandable priorities and safe retreat behavior. Soldiers need formation movement, engagement decisions, reloading, morale, and retreat. Enemy commanders need constrained resources and believable objectives.

Use simplified simulation for distant activity while keeping its resources, casualties, orders, and ownership consistent. Streaming scenery out of memory must not erase supplies, reset battles, restore destroyed buildings, or freeze important campaign outcomes. Maintain a persistent world state that survives visual streaming and save/load.

After combat, show the consequences: spent ammunition, wounded personnel, damaged infrastructure, lost supplies, occupied positions, and disrupted production. Recovery should create interesting decisions while allowing the player to rebuild and continue. Confirm character casualty and final campaign failure rules before making progression permanently punishing.

If the original city falls, let surviving people, officers, family members, and transportable supplies retreat when circumstances permit. Establish a smaller camp elsewhere, rebuild contacts and logistics, raid occupation supply routes, gather forces, and attempt recapture. Preserve the identity and condition of the occupied city so returning to it has continuity. Moving across the colonial map must involve distance, time, food, intelligence, and access to friendly territory. Do not erase the enemy occupation or automatically restore lost resources during relocation.

## Visual direction and interface

Aim for a convincing period landscape: worked fields, worn timber, masonry, muddy routes, forests, cloth, musket smoke, and contrasting settlement and battlefield soundscapes. Establish a small consistent art direction before expanding the asset library. A polished small scene is the first quality reference for the rest of the game.

Design the interface around the current role. Settlement view emphasizes resources, workforce, construction, and warnings. Command view emphasizes units, morale, ammunition, orders, terrain, and intelligence. First person emphasizes immediate combat and concise squad orders. Maintain consistent visual language, readable text, useful tooltips, and configurable controls.

## Development machine and technical direction

The inspected development PC reports an AMD Ryzen 9 9950X3D2 with 16 cores and 32 logical processors, 61.6 GB usable system RAM, an NVIDIA RTX 5090 with approximately 32 GB VRAM, and Windows 11. The active display was running at 2560 × 1440. Godot 4.7.2 and Epic Games Launcher are installed; Epic's engine installation manifest lists no installed Unreal Engine.

The internal NVMe SSD had approximately 28 GB free at inspection. D: and E: are large external USB Seagate Expansion hard drives with substantial free space. Resolve active project, engine, build-cache, and asset storage before downloading a large production toolchain. Do not silently delete or relocate existing user files. Avoid assuming external hard-drive capacity provides SSD streaming performance.

The user's pinned production goal selects Unreal Engine for the native production build and Blender for original 3D assets. Verify the toolchain and storage plan, then establish the Unreal project and asset pipeline. World streaming becomes relevant as the region expands; do not add unnecessary complexity to a tiny first test map. Choose a stable compatible engine version and document it. Preserve the Godot mechanics prototype as a working reference and identify which systems require rebuilding in Unreal.

Development repository: https://github.com/burnzzzstock-ops/Revolutionary- . The first runnable mechanics and scale sandbox uses installed Godot 4.7.2. Unreal is now the selected production path, but its installation and build must be verified rather than assumed. Preserve portable campaign data and specifications and document migration costs; do not discard working systems. The user has explicitly requested multiple Astra 6.3 production threads, coordinated specialist agents, Blender, and a secondary Google Gemini Neon/Nano Banana production prompt. Use productive available concurrency with exclusive file ownership and one integration coordinator.

Second build target: https://www.spawn.co/@burnzzz0/revolutionary-the-founders-band@dev . A separate Spawn 7 prototype is live in the dev room at commit `138c6776d9dc758ac309df801c2349f639ca0b96`, with a clean compile, 20 actual gameplay checks and pure-rule checks passed. It has the basic village economy, capped named band, officer control, supplies, council, independent commissions and a 16-raider encounter. Continue using Spawn's typed-property JavaScript runtime and its own persistence/rendering APIs. Reconnect durability was not separately tested. Keep implementation status separate from the native game; no Godot import or standalone Spawn export is assumed. A dev push and public release are distinct. Do not read room chat or mentions under the game-file-only access grant. Read `docs/SPAWN_STATUS.md` for exact controls and limitations.

Set an initial performance goal of stable 1440p at 60 FPS during representative gameplay on this PC. This is a target to measure, not a guarantee. Profile CPU time, GPU time, frame-time spikes, memory, AI, pathfinding, draw calls, smoke, shadows, and streaming. Benchmark settlement activity and combat together, including camera transitions. Scale simulation detail, animation, visibility checks, and rendering by relevance and distance. Increase unit counts only after measuring them.

Use two separate product budgets: at most 100 members in the player's personal band, and a maximum target of 5,000 soldiers total across all factions in a major battle. Give familiar companions richer detail than distant autonomous formations while preserving consistent casualties, ammunition, morale, orders, and identity. Test formation movement, batched updates, animation detail, visibility, and crowd rendering. Measure a representative combined battle before claiming the frame-rate goal. Any existing 15,000-soldier result is an archived technical stress test outside current product scope and must not be presented as the planned game scale or full-game performance.

Use the hardware effectively while keeping the editor and desktop responsive. Avoid treating maximum hardware utilization or enabling every rendering effect as the definition of quality. Record benchmark conditions and distinguish actual gameplay frame rate from results that depend on upscaling or frame generation.

## First playable milestone

Build one compact continuous map representing one of the seven starting regions, with a small village, farms, a few workshops, inexperienced militia, a resource area, a road, a bridge or defensible crossing, and an enemy approach. Give the player enough time to establish a small economy, recruit troops, prepare defenses, fight one attack, and recover afterward. Add a colonial-map selection and campaign-state foundation so the initial region can grow into the broader design without presenting all seven regions as finished content.

Include a small set of buildings, visible workers, basic resource production, resource-limited recruitment, at least two friendly units with eligible leaders, an enemy force, overhead selection and commands, first-person leader control, one functional period firearm, tactical pause, slow motion, morale or retreat behavior, a win/loss condition, and save/load. Keep the initial troop count adjustable for benchmarking rather than promising thousands of fully simulated soldiers immediately.

Preserve the 100-person limit, the council, commissions, evacuation, camp and recapture. Test how a promise survives a lost village, a changed crew or an appointment. Keep the automated supply route and differences in order arrival times visible to the player. Continue toward visible autonomous armies and a measured 5,000-person battle across all participants. Verify the native and Spawn targets independently.

The milestone is complete when the player can place and staff useful buildings; see resources produced and spent; recruit troops with a real economic cost; issue orders; enter an officer's first-person view; fight and return to command; observe a clear outcome; and save, quit, and reload without losing world state. Package a runnable Windows build and report exactly what was tested.

## Archived Godot reference · version 0.2

The native Windows/Godot prototype has been built and tested. It includes the settlement economy, local/outside recruitment, separate store/wagon/army inventories, officer possession, overhead orders, a 100-member cap, distinct companion identities, appointments, three council policies, independent commissions and save/load. Press P for Company & council. Commissioning transfers the leader and six volunteers with real resources; they leave direct control and retain their identities. Independent generals recruit and report through campaign records, with individual treasury-support controls. They do not yet field visible armies.

Verification passed 115 campaign, 29 integration and 50 scene assertions, the separate battle suite, two headless smokes, and four Windows release renderer runs including commission/save/load. The Windows ZIP passed its integrity check. The current save schema is 2 and does not load earlier prototype saves. Inspect the latest repository and validation report before continuing; this paragraph is a handoff snapshot, not proof that later edits have been tested.

The artwork remains temporary procedural geometry and the geography is a compressed continuous scaffold. Full historical terrain, richer politics and relationships, succession, occupation recovery, visible autonomous armies and representative battles at the 5,000-total target remain unfinished. Earlier milestone language above describes the intended sequence; preserve and extend the basic company/council/commission systems already delivered rather than implementing duplicates.

## How to work with me

Ask important design questions in small batches, recommend an option when useful, and explain the practical tradeoff. Preserve my answers in the specification. Continue independent authorized work while waiting for answers, but do not decide a fundamental preference for me and present it as settled.

Keep a short prioritized backlog and a record of confirmed decisions. Start with the smallest complete gameplay loop, then improve its feel, presentation, AI, and scale. Use temporary assets where necessary and identify them honestly. Report what exists, what runs, what has been tested, what remains rough, and the next concrete milestone. Do not replace implementation with repeated planning, and do not equate a compelling concept or screenshot with a completed game.

The immediate objective is a playable foundation that proves this combined settlement-and-battle experience. The long-term objective is a distinctive, polished Revolutionary War game with the production ambition described above.

## Technical references

- Epic Games: [Hardware and Software Specifications](https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-and-software-specifications-for-unreal-engine)
- Epic Games: [World Partition](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine)

## Historical starting-region references

These sources inform regional context; the seven starting villages and their gameplay emphasis above are proposed game design.

- National Park Service: [Boston's Revolutionary War](https://www.nps.gov/bost/learn/historyculture/rev-war.htm)
- Museum of the American Revolution: [Continental Army in the Hudson Highlands](https://www.amrevmuseum.org/virtualexhibits/among-his-troops/pages/continental-army-along-the-hudson)
- National Park Service: [What Happened at Valley Forge](https://www.nps.gov/vafo/learn/historyculture/valley-forge-history-and-significance.htm)
- National Park Service: [Lafayette and the Virginia Campaign](https://www.nps.gov/york/learn/historyculture/lafayette-and-the-virginia-campaign-1781.htm)
- National Park Service: [Southern Campaign of the Revolution](https://home.nps.gov/places/southern-campaign-of-the-revolution-national-heritage-corridor.htm)
- New Georgia Encyclopedia: [Revolutionary War in Georgia](https://www.georgiaencyclopedia.org/articles/history-archaeology/revolutionary-war-in-georgia)

Hardware observations were gathered from the local machine on December 13, 2026, using the user's America/Chicago date context. Disk space and available memory may change.
