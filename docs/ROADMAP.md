# Revolutionary roadmap

## Current milestone · Unreal 0.10.1 for Windows

In Who comes home? a decision at the Sawyer household changes the working village. Bring Jonas Fiske home, find someone to cover the vacant place or leave him working late. A late shift earns extra output and can leave Jonas injured. Watch the same crossing from above and from Nathaniel’s position. Nearby fit people, leadership, supplies and morale change the result. A later independent patrol can help if it is in place. The first defense takes place before Daniel can receive a commission.

[Play the chapter](../production/Revolutionary/PLAY-WINDOWS.md) · [Validation](VALIDATION.md) · [Performance](PERFORMANCE.md)

## Next priorities

Repeat the workforce test under controlled background load. The 0.10.1 graphics check varied from roughly 3 FPS to more than 96 FPS on the same settings in a new process. Collect thread and GPU traces on a slow run before changing the quality preset. Keep the entire approach visible when the right panel is open.

1. **Place a house.** Import and verify the [Blender foundation and frame](../art/construction/README.md) with the finished house. Preview a footprint, verify access and show its cost. Use the village crew, a real delivery and visible construction stages. Save a half-built house. Count its occupants only when it is ready.
2. **See who came home.** Follow a named replacement from a doorway to the workplace and back. Make an absence and a return as legible in the scene as they are in the book. Improve close-up faces and clothing, especially where allies mix with the company.
3. **Make a second defense matter.** Show when a distant request can arrive in time and when an independent command has competing needs. Expand individual movement and the consequences of abandoning a position. Profile longer sessions with the village running.

Then bring the tested clock and family rules into the live save. Exercise succession and interrupted orders. Connect two settlements by a continuous road with measured travel costs before extending the colonial world.

## Playable references and current limits

[Godot 0.6](PLAY.md) remains the runnable reference. It includes working villagers, the draft team, six opening decisions, occupation, ridge camp, a return to the crossing and four repair outcomes. Its workforce control is **V** and its journal is **J**. Preserve its builds, save slots and test instructions during the Unreal migration.

The [standalone OpenGL preview](../production/Revolutionary/Preview/README.md) shares portable campaign rules and keeps its own interface. **J** invokes relief there. Its 0.7 source writes a new save filename and reads older files only when newer slots are absent. The Unreal Work Book is not part of that preview interface.

Unreal currently contains one village and crossing, fixed construction plots and a timed defense resolved through presence and supplies. Officer view provides movement and command. Named wounds, real inventories and chapter recovery exist, while full individual combat, richer relationships and active family succession remain unfinished. The camera shows up to 12 living people in each of the first two active independent commands. Their campaign decisions run separately from the player. The horses and some scenery remain procedural art.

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
