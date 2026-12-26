# Revolutionary roadmap

## Current milestone · Unreal 0.29 for Windows

After a successful personal rescue, leave with one chest or defend two against five redcoats. Deliver supplies with your scouts, invest in a hospital and hear from the household caring for an injured volunteer. Treat stranded men or send provisions when the patrol cannot depart. [Try the two new starts](../production/Revolutionary/PLAY-WINDOWS.md).

Next, connect a recovered man's memories to his work on the next patrol. Explore ongoing supply needs for the hospital. These are still local encounters in Alder Brook. The longer journeys and continuous thirteen-colony world remain future work.

## Earlier milestone · Unreal 0.28 for Windows

Sawyer leads the volunteers on three routes near Alder Brook. They spend supplies and fight independently. A messenger can ride to town and return with two new recruits, or the player can take a party to the fight. The village retains the consequences. [Try both starting points](../production/Revolutionary/PLAY-WINDOWS.md).

## Earlier milestone · Unreal 0.27.1 for Windows

British hunters track the returning party. Follow the team, hide with packs or fight back. At the fork, a supplied independent company can spend its own rounds, suffer injuries and withdraw or win without intervention. Sawyer remembers a flank saved. Both encounters use the native scouting ground and live rosters.

**Next field work.** Make a named wounded volunteer the reason to visit a household after a battle. Vary when the patrol arrives and where it comes from. Measure whether the player can read the two firing lines from the trail. The action covers the Alder Brook approaches. Persistent free roaming across the colonies is a longer-term goal.

## Earlier milestone · Unreal 0.26.1 for Windows

Birch Road now has two ambush locations, a timed opening volley, a wider wagon escort and a choice at the quartermaster. Daniel can leave with six named volunteers to lead an independent force. A saved expedition or petition can be resumed. Two shortcuts let players try the volley or the commission immediately.

**Next field work.** Give the independent company a reason to call for help. Let the player risk delaying a return to protect a family or bring back an injured friend. Watch the horse team on sharp turns with slack in the lead. Vary escort behavior and improve musket handling.

## Earlier milestone · Unreal 0.25 for Windows

Birch Road takes six to eight people away from the company. The player can follow the signs or lead the group on foot, hold at a log, let the guards pass, spring the ambush or retreat. The family's cut of the haul reaches the village economy only on delivery. The scouts' lodge uses those goods to lower the cost of subsequent outings.

## Earlier milestone · Unreal 0.24 for Windows

The Long Watch puts a playable action encounter in the current Alder Brook village. A lieutenant and sergeant lead the same company you manage at home. Six nearby people give different accounts of a damaged cart. A food parcel can help the ferry household or treat somebody on the line. A player can walk the trail, place a rail, post a lookout, run a cartridge shop, switch officers, aim, reload and call for a volley. The watch can repeat with larger patrols.

**Playtest next.** Can a new player find the crossing, recognize who is talking, and understand why someone fell? Time the first shot, check whether the rail protects the right people and compare early and close volleys. Then let familiar companions lead a moving scout party beyond the bridge. Keep the village and the same people central to the next task. The watch currently has four stops, one enemy approach, 10 to 18 attackers and recoverable wounds. The full campaign, battlefield scale, character animation and 13-colony geography remain in development.

## Earlier milestone · Unreal 0.23 for Windows

A Winter Share carries an Orchard sponsor into the harvest at Mill Hollow. Ruth Bell needs grain before November. Supplying Alder Brook instead can cost the player the sponsor's loyalty. Actual receipt of a later delivery can repair part of the loss. A small harvest might leave no surplus at all.

The Second Visit brings the company back to the same households. What you paid for, who went hungry and who will vouch for you can change the terms. The next hearing can spend loyalty or village funds. A general can answer independently. Each trial has its own saves.

Orchard Ridge sits on the new north branch of Mill Road. The company can visit two households, fund a repair, collect timber and return home without changing maps. The two Reeds walk to the work and back. Their day away from the yard costs local production. Revisit the store to supply households and trade again.

The Mill cart now runs under standing orders. One trip can prevent missed meals, send grain to Alder Brook or support a named independent general. Reopen either journal and check who received the food and who paid.

[Player guide](../production/Revolutionary/PLAY-WINDOWS.md) · [Validation](VALIDATION.md) · [Performance](PERFORMANCE.md) · [Spawn](SPAWN_STATUS.md)

## Next priorities

**Finish the playable campaign before visual polish.**

1. Connect the winter share to the next spring's planting. Let the sponsor weigh a new request against the signed result and give each household a reason to take a different view.
2. Let the founders' family and trusted companions respond to supply choices over multiple seasons. Keep the commander's decision distinct from the player's request.
3. Connect these regional stakes to historical campaigns and expand toward seven playable starting communities in the thirteen colonies.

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
