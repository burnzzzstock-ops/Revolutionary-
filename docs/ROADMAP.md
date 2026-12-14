# Revolutionary roadmap

## Current milestone · Unreal 0.7 for Windows

The **Work Book** connects staffing decisions to actual village output. **J** opens the book, **minus / equals** releases or assigns one worker, and the list shows persistent civilian names, assigned crews, available hands and input shortages. **J** returns to the selected site. **Esc** returns without moving the camera. A released civilian can transfer to another shift or join the personal company under the same name. Staffing and identities survive the new save format.

The village also features an animated two-horse draft team attached to the supply wagon. Its movement follows the existing journey and simulation time. Pauses and route holds stop travel. The team remains visual presentation of the delivery system, with animal needs and physical pulling still ahead.

The Windows 0.7 build passed a two-process save test and rendered the crew, wagon and officer at 4K and 1440p. [Play the chapter](../production/Revolutionary/PLAY-WINDOWS.md), [review verification](VALIDATION.md) or [inspect performance](PERFORMANCE.md).

## Next priorities

1. **Make loyalties personal and legible.** Show who remembers a decision, why their loyalty changed and how that affects an appointment, commission or request. Connect shortages, promises and wounds to existing named records before expanding the cast.
2. **Improve battle feedback.** Make delayed orders, current destination, supply shortages, pressure, wounds and retreat outcomes clear in command and officer views. Keep the timed defense's limits explicit while developing richer tactics.
3. **Improve realism in the art.** Refine human proportions, faces, clothing, horse anatomy and movement, harness joins, road edges and building materials. Preserve a coherent village palette and profile each change on the actual scene.

After this village pass, integrate the tested clock and family candidates into a versioned live campaign. Exercise succession, unavailable officers and interrupted saves. Then connect two settlements with a continuous road and measured travel costs before extending the colonial world.

## Playable references and current limits

[Godot 0.6](PLAY.md) remains the runnable reference. It includes working villagers, the draft team, six opening decisions, occupation, ridge camp, a return to the crossing and four repair outcomes. Its workforce control is **V** and its journal is **J**. Preserve its builds, save slots and test instructions during the Unreal migration.

The [standalone OpenGL preview](../production/Revolutionary/Preview/README.md) shares portable campaign rules and keeps its own interface. **J** invokes relief there. Its 0.7 source writes a new save filename and reads older files only when newer slots are absent. The Unreal Work Book is not part of that preview interface.

Unreal currently contains one village and crossing, fixed construction plots and a timed defense resolved through presence and supplies. Officer view provides movement and command. Named wounds, real inventories and chapter recovery exist, while full individual combat, richer relationships and active family succession remain unfinished. Independent generals operate through campaign records. The horses and some scenery remain procedural art.

The Godot reference supplies seven starts on a compressed continuous scaffold. The complete historical landscape, streaming cities, visible independent armies and wider alternate-history campaign remain future work. The [Spawn development version](SPAWN_STATUS.md) has a separate implementation and verification record. Keep public publication separate from development updates.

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
