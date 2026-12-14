# Revolutionary roadmap

## Current milestone · Unreal 0.15 for Windows

Choose a timber yard, commit village supplies and follow two named builders with their cart. Once the crew has raised the shed, open a job for a neighbor, arrange relief during a family emergency and see what the yard contributes during a defense.

[Player guide](../production/Revolutionary/PLAY-WINDOWS.md) · [Validation](VALIDATION.md) · [Performance](PERFORMANCE.md) · [Spawn](SPAWN_STATUS.md)

## Next priorities

1. **Make room for farms.** The current grid permits 14 yard centers before the first house and four afterward at the suggested home site. Replace some reserved plots with checked alternatives. Fit a farm with fence gates, planted beds, worker aisles, a clear cart approach and a route to the store. Preserve old sites and all in-flight journeys.
2. **Distinguish the workforce.** Give Enoch and Reuben distinct faces, hair and builds. Keep identities recognizable in care, work and volunteer roles. Improve the fit of hands on the tools and make a second family decision matter.
3. **Keep people separated in motion.** The opening company makes space for eastern yard deliveries. Reproduce the near-overlap of Nathaniel and Caleb 8.35 seconds after ordering a crossing. Test staggered arrivals and avoid changing existing save outcomes. Extend this to moving traffic, the independent patrol and larger companies. Keep the camera, collision and simulation consistent while passing command between officers.

### Reproduce the site survey

Run [Test-Yards.ps1](../tools/Test-Yards.ps1) with a fresh output path and an LLVM-MinGW compiler.

    ./tools/Test-Yards.ps1 -Compiler clang++.exe -OutDir ../yard-survey

The runner checks both starting layouts over 3,600 integer centers each. The CSV lists the accepted sites, delivery times in ticks and route point counts. The earlier [placement pilot](../tools/Test-Placement.ps1) is a geometry study for a larger site and future farms. It does not certify live placement. Its experimental field at (−22, 28) needs separate approaches for the handcart and farmhands. The ordinary straight approach hits the fence.

Then bring the tested clock and founder rules into the live save. Exercise succession and interrupted orders. Connect two settlements by a continuous road with measured travel costs before extending the colonial world.

## Playable references and current limits

[Godot 0.6](PLAY.md) remains the runnable reference. It includes working villagers, the draft team, six opening decisions, occupation, ridge camp, a return to the crossing and four repair outcomes. Its workforce control is **V** and its journal is **J**. Preserve its builds, save slots and test instructions during the Unreal migration.

The [standalone OpenGL preview](../production/Revolutionary/Preview/README.md) shares portable campaign rules and keeps its own interface. **J** invokes relief there. Its 0.7 source writes a new save filename and reads older files only when newer slots are absent. The Unreal Work Book is not part of that preview interface.

Unreal currently contains one village and crossing, adjustable house and timber yard sites, fixed farms and workshops, and a timed defense resolved through presence and supplies. Officer view provides movement and command. Named wounds, real inventories and chapter recovery exist, while full individual combat, richer relationships and active family succession remain unfinished. The camera shows up to 12 living people in each of the first two active independent commands. Their campaign decisions run separately from the player. The horses and some scenery remain procedural art.

The Godot reference supplies seven starts on a compressed continuous scaffold. The complete historical landscape, streaming cities, larger autonomous armies and wider alternate-history campaign remain future work. The [Spawn development version](SPAWN_STATUS.md) has a separate implementation and verification record. Keep public publication separate from development updates.

## Locked direction

- Patriots first, single-player Windows, beginning at fictional Alder Brook in Massachusetts in May 1775. City economy remains the main experience.
- A personal company of at most **100 distinct people**. Trusted companions can take real people and stores into independent commands outside direct player control.
- Major battles target at most **5,000 total combatants** as a later milestone. Archived 15,000-primitive stress tests remain technical history.
- One continuously traversable thirteen-colony world with seven starting areas. Keep local villages and encounters at full scale, with planned 10-to-1 compression on long connecting routes.
- The founder stays at headquarters by default. Nathaniel is first in succession when eligible. Implement the accepted wound, capture and succession rules with persistent identities.
- The planned campaign clock advances one game hour in five real minutes, with real-time encounters, pause and slow motion. These clock and family decisions still require live integration.

The [integration decisions](SLICE_DECISIONS.md) govern these rules. Remaining design work concerns specific village sites, wider political relationships, regional travel tuning and naval scope.

## Verification and production gates

Use Unreal 5.9 for production and check 5.8 in an isolated copy. Keep Godot 0.6 playable. One coordinator integrates shared changes, and GPU checks run one at a time. Preserve inventories, cargo, people, assignments and orders across saves, view changes and recovery.

Run the relevant portable, interface and persistence checks before packaging. Measure representative gameplay with workers, the wagon, characters, terrain and effects active. Report frame times and competing GPU load against the 1440p/60 goal. A static capture or CPU throughput result does not establish a functional large battle or final-game performance.
