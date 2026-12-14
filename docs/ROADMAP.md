# Revolutionary roadmap

## Current milestone · Unreal 0.11 for Windows

A House on the Brook connects the first player-sited house to Alder Brook's working population. The road determines where a handcart can arrive. Two named hands bring the wood and raise the house. Four new workers join only after the crew finishes. The six petitions, Sawyer family dilemma, crossing, recovery and independent commission still share the same chapter.

[Play the chapter](../production/Revolutionary/PLAY-WINDOWS.md) · [Validation](VALIDATION.md) · [Performance](PERFORMANCE.md)

## Next priorities

The current art pass still needs a hand grip and task motion for the builders. Fit the approaching column and both feet of the construction crew inside the available screen area. Repeat the timber-frame camera under controlled load and inspect the long frames before adjusting the presets.

1. **Meet the household.** Let the player select the front door and follow one of the four new workers to a job, into service or back home after an absence. Improve faces and clothing at close range. Preserve home assignments and relationships on reload.
2. **Expand the village.** Give farms and workshops the same siting feedback. Replace reserved building positions with explicit paths and flexible fields. Handle conflicting cart trips, difficult ground and congested entrances.
3. **Make a second defense matter.** Show when a distant request can arrive in time and when an independent commander has competing needs. Keep profiling the moving village, patrol and crossing together with the camera at street level and overhead.

Then bring the tested clock and family rules into the live save. Exercise succession and interrupted orders. Connect two settlements by a continuous road with measured travel costs before extending the colonial world.

## Playable references and current limits

[Godot 0.6](PLAY.md) remains the runnable reference. It includes working villagers, the draft team, six opening decisions, occupation, ridge camp, a return to the crossing and four repair outcomes. Its workforce control is **V** and its journal is **J**. Preserve its builds, save slots and test instructions during the Unreal migration.

The [standalone OpenGL preview](../production/Revolutionary/Preview/README.md) shares portable campaign rules and keeps its own interface. **J** invokes relief there. Its 0.7 source writes a new save filename and reads older files only when newer slots are absent. The Unreal Work Book is not part of that preview interface.

Unreal currently contains one village and crossing, player-sited homes and fixed workplaces and a timed defense resolved through presence and supplies. Officer view provides movement and command. Named wounds, real inventories and chapter recovery exist, while full individual combat, richer relationships and active family succession remain unfinished. The camera shows up to 12 living people in each of the first two active independent commands. Their campaign decisions run separately from the player. The horses and some scenery remain procedural art.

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
