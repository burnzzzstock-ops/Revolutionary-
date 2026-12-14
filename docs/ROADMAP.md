# Revolutionary roadmap

## Current milestone · Unreal 0.9 for Windows

The Return Fare links one family to civilian work, the wagon and an independent command. The third petition changes Daniel Sawyer's loyalty. After the first delivery, Jonas Fiske can help a farm or timber crew according to the promise. The family book opens his assigned shift and Daniel's service record. A later commission gives Daniel six volunteers. He may accept or decline a request to watch the bridge. The player can follow the group without controlling it.

[Play the chapter](../production/Revolutionary/PLAY-WINDOWS.md) · [Validation](VALIDATION.md) · [Performance](PERFORMANCE.md)

## Next priorities

1. **Who comes home?** Give the player a choice to recall a named worker before danger. Make absence, a replacement, an injury and a return visible at the workplace and in the book. Preserve them through retreat, reload and recapture.
2. **At the crossing.** Replace the timer-led defense with a moving encounter and a visible retreat. Let an independent command's actual presence change the village outcome. Keep its separate food and objectives.
3. **A longer journey.** Soften the angular reins over the far horse, widen the clay turnout and check the crossbar at a walk. Distinguish Daniel’s group from the company when they share the bridge. Check wheel contact, camera obstruction and long-frame stalls during an extended interactive session. Keep the existing 4K and 1440p views comparable.

Then integrate the tested clock and family candidates into a versioned live campaign. Exercise succession and interrupted saves. Connect two settlements with a continuous road and measured travel costs before extending the colonial world.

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
