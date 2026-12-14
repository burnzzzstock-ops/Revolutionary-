# Revolutionary roadmap

## Current milestone · Unreal 0.8 for Windows

The village has seven new Blender assets, a procedural pasture, paths that follow built lots, animated water, a more detailed bridge and a new sky. Woodland placement reserves current and future work plots. **Show site** frames a named civilian from the live roster. **F** temporarily follows the draft team. Both views share the active defense countdown, order status, supply figures and return objective. The camera never owns an inventory or advances a separate simulation.

[Play the chapter](../production/Revolutionary/PLAY-WINDOWS.md) · [Validation](VALIDATION.md) · [Performance](PERFORMANCE.md)

## Next priorities

1. **A promise to the crew.** Tie one existing petition to a specific household and companion. Show the promise, the immediate village cost and how the companion remembers it in their service record. Carry the effect through occupation, a commission and a save round trip.
2. **A credible journey.** Seat a driver, give the horses natural transitions and grounded steps and make the wagon turn at the end of its trip. Check all six camera directions through the bridge, an interrupted trip and an unloading stop.
3. **Defense and retreat.** Replace the timer-led defense with full encounters. Show people falling back, taking losses and returning to civilian work. Demonstrate that an ally’s separate objective changes what the village can count on.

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
