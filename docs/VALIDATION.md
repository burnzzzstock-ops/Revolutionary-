# Game validation

## Unreal 0.29 · Hold the Clearing

[Player guide](../production/Revolutionary/PLAY-WINDOWS.md) · [Frame measurements](PERFORMANCE.md)

### Can the same scouts bring the chests home?

[WestStarts](../tools/WestStarts.cpp) plays through the first wagon raid, Sawyer's commission and the mounted request. It takes the personal relief route to create both new trial profiles. The first save in each pair lets the player back up a step. The second is paused at the decision. All four slots are serialized and read from disk.

In **Hold the Clearing** Nathaniel Mercer commands six scouts. The first fight leaves the volley 8.2 seconds from ready. Holding for both chests draws three men from the west and two from the east. With no officer shot, Sawyer's departing company accounts for one redcoat. A volley at 8.2 seconds and another at 17.2 seconds win both chests in this particular replay. Robert Foster and Peter Mason carry them back. No village resources appear before the depot accepts the party.

The [counterattack tests](../production/Revolutionary/Tests/Counterattack.cpp) cover three routes, early and late volleys, the covering fire window, first-person shots, sidesteps and withdrawal. [Homecoming](../production/Revolutionary/Tests/Homecoming.cpp) checks the one-chest return, both chests, timeout, losing the stores, officer availability, construction, insufficient timber, overflowing stock, malformed saves and resuming patrols after injury.

### Who needs the supplies?

In **The Field Hospital** Ezra Pike takes in Benjamin Webb at 83 health. These results use independent runs from that profile, spending at most one chest on construction. Final health is capped at 100. The hospital starts helping when it opens, six simulation seconds after payment. The request closes after 25 seconds from regrouping. The two-chest trip has already used 4.7 seconds of that time.

| Choice | Health without hospital | Health with hospital | Loyalty | Village support |
| --- | ---: | ---: | ---: | ---: |
| Call the surgeon | 100 | 100 | 68 | 73 |
| Feed the household | 91 | 100 | 64 | 76 |
| Keep the stores | 83 | 93 | 62 | 73 |
| Let the request expire | 83 | 93 | 61 | 73 |

**Recovery after repeated losses.** Starting from the earlier save, declining each rider and repeatedly feeding the households without a hospital took William Cooper from 31 to 39 health on the sixth return. Only three of seven volunteers were fit. Waiting for another patrol could never trigger another treatment. Pressing **6** in the depot paid 2 food and 4 funds to get William to 40. The patrol resumed. The longer run reached sortie 11 using depot aid when necessary. A separate run delayed past the end of the company's food supply, then restored a volunteer and transferred seven rations. The seventh patrol departed.

### Windows build verification

The Unreal 5.9 Development package passed 30 launch and save checks. The extracted 108-file beta includes 16 profiles with paired saves and separate fresh starts for Birch Road and The Long Watch. We validated nine 4K Ultra shortcut configurations. All eight [road and household profiles](../tools/Test-WestStarts.ps1) restored both slots using disposable copies and the packaged executable with graphics disabled. This verifies the scenario entry points and game state. It does not simulate a person pressing every key.

All 28 previous release test saves restored unchanged. The 12 older scouting and patrol shortcut saves were byte-identical to their 0.28 versions. Two independent generations of all 36 shortcut and bonus fixtures matched. All 95 portable test programs passed. The same gameplay source compiled as an Unreal 5.8 editor module in a separate folder. The Windows package uses 5.9.

**Regression checks.** We ran nine Unreal 5.9 editor tests. One earlier run failed the combined BrookWatch household checkpoint at stage four. All nine tests passed on the same executable with new disposable slots. We split that assertion into separate interaction, write, read and byte comparisons. The fresh build then passed, as did 270 additional portable disk round trips. The original cause remains unconfirmed.

An MSVC build with fast floating-point arithmetic read 36 generated save files and checked 5,865 game states across retreat, expiry, combat, delivery and care. The portable [aftercare](../production/Revolutionary/Tests/Aftercare.cpp) suite checks eligibility, expiry, payment and the next patrol. The [field art](../production/Revolutionary/Tests/FieldArt.cpp) checks stable actor identities, firing times, cover, cargo and the hospital kit.

**Save boundaries.** ALDER13 BROOK-1 wraps ALDER12 RIDER-1 only once an additional record is needed. Restoring a corrupt or inconsistent wrapper leaves the current session intact. The household is a portrait and conversation with a named resident. There is one patient per injured return. The hospital is a fixed plot, and the care visit does not simulate walking the patient to a bed. This slice is confined to Alder Brook's roads.

## Unreal 0.28 · A Rider for Alder Brook

[Windows guide](../production/Revolutionary/PLAY-WINDOWS.md) · [Performance](PERFORMANCE.md)

### A decision at the depot

The shortcuts are generated by running an ordinary raid, delivering the wagon, giving Daniel the ferry bread, signing his commission and returning to the village. Neither new shortcut opens a scouting expedition. The first patrol leaves with the same seven volunteers used by the company roster. At its first roll call under fire a short or hard-pressed patrol can send a fit volunteer. The player has no direct orders for Sawyer.

The **Answer the Rider** save opens with 39.8 seconds left at Birch Fork. Josiah Hayes has brought word that Ephraim Ellis is wounded. Edward Cole and Simon Bennett are available near the depot. These measurements come from replaying that save in the portable C++ simulation. Changes in loyalty include the outcome of the battle. Wounds count hits, so a man can be counted twice.

| Response in this save | Time to help | Outcome | Wounds | Change in Sawyer's loyalty |
| --- | --- | --- | ---: | ---: |
| Send the two volunteers immediately | 10.1 s | Held | 5 | +6 |
| Lead the scouts, volley and shoot | 4.6 s to establish contact | Held | 4 | +7 |
| Lead the scouts and stay with him | 4.6 s to establish contact | Held | 5 | +7 |
| Decline | No column | Withdrew | 5 | −3 |
| Ignore him | No column | Withdrew | 5 | −4 |
| Order the column with 10.1 seconds left | Late | Withdrew | 5 | −1 |

The battle resolves before a column arriving on the final tick can change it. Ordering the same column one tick earlier saved this line. Late volunteers and their cargo meet the survivors at the depot. They do not switch back to the player's company. A refusal and silence leave different memories.

### Reproduction and limits

- [Tests/Ranging.cpp](../production/Revolutionary/Tests/Ranging.cpp) checks the three local routes, wounds, independent shots, resupply, regroup and recall. [Tests/Relief.cpp](../production/Revolutionary/Tests/Relief.cpp) checks interrupted journeys, timing, guard identities, finite stocks and the handoff.
- [Tests/Riders.cpp](../production/Revolutionary/Tests/Riders.cpp) exercises village time without an expedition, the paused letter, both save readers, personal intervention, returning to the village and starting another raid. It rejects a damaged record without replacing the current chapter. The new ALDER12 RIDER-1 wrapper accepts only earlier chapter types inside. Old BIRCH saves can still finish their encounter.
- [Tests/Mounted.cpp](../production/Revolutionary/Tests/Mounted.cpp) checks a single figure per identity, the physical rider and escort and planted feet. The horse and saddle are procedural. Mounting and dismounting are immediate. Dispatch begins with a muster at the depot yard. Patrols rotate among three local sites. This is a regional simulation. The whole thirteen-colony map remains future work.
- The additional local scenario sweep compared nine answers at the deadline and earlier, checked the cast for repeated identities, loaded all 24 distributed saves from 0.27.1 and completed 543 journal replays including those saves. In the rendered inspection, the freight wagon and the store roof initially obscured the messenger. A separate yard rendezvous and camera clearance around the buildings address both cases.

### Windows save interoperability

The first Windows replay rejected a rider location calculated by another compiler. The patrol reader now compares both axes of the British positions and aim points with a tolerance of one billionth of a metre. It keeps the serialized coordinates, roster checks and save integrity checks. The regression accepts an adjacent floating-point value and rejects a tenth of a metre of drift. A separate Microsoft C++ build with /fp:fast opened 32 test records from the new generator and 24 prior trial saves, then repeated the nine response scenarios with 575 total journal checks. This run produced the same outcomes as the portable compiler.

## Unreal 0.27.1 · The British Hunt

[Windows guide](../production/Revolutionary/PLAY-WINDOWS.md) · [Performance](PERFORMANCE.md)

### The cost of waiting

The same six-person parties left cover at 15 metres and fired by command. On each road they tried a light pack and the full team with delays of 0, 1, 3, 4, 10, 15 and 50 seconds after loading. All 28 runs returned and unloaded, with 2,237 successful restores along the way. Here are two of the wagon timings. A hit includes a graze, and one person can take several hits.

| Route | Delay | Hit events in pursuit | Scouts put out of action |
|---|---:|---:|---:|
| Birch Bend | None | 9 | 0 |
| Birch Bend | 10 seconds | 11 | 2 |
| West Hollow | None | 6 | 0 |
| West Hollow | 10 seconds | 10 | 2 |

[BritishHunt](../production/Revolutionary/Tests/BritishHunt.cpp) passed 5,862 checks including 5,706 restores. The hunters track a last sighting and can pick up the trail again. The last officer and the minimum carriers needed to unload remain able to walk. This keeps a wounded party from being stranded with an undeliverable load.

### An independent fight

[SawyerRoad](../production/Revolutionary/Tests/SawyerRoad.cpp) passed 3,696 checks. In the unassisted full-strength case, Daniel spent 28 rounds over 22 seconds and three volunteers were wounded. Covering his first volley with four scouts and a well-aimed officer shot ended that fight without those wounds and saved 21 of his rounds. The player's company spent five. Another test exhausted Daniel's ammunition and forced him back.

[RoadContact](../production/Revolutionary/Tests/RoadContact.cpp) exercised two consecutive raids on each route, with 110 restores. A copy of the party returned to the depot early while Daniel's fight continued. A second copy joined him, finished the fight and went on to meet a larger pursuit. This caught two defects. A scout could be trapped by the reserve files after a commission, and the final officer shot could desynchronize a muzzle flash during a save. Both cases now run in the portable suite. The first overhead capture also revealed that the smithy roof obscured one firing line. The final encounter moved north into the clearing. Its approach now has a clearance check against the smithy on both trails.

A separate local input harness exercised 96 combinations of trail, party size, range, controls and cargo. All delivered, tested a lodge and followed the commission into a second outing. Hiding immediately with packs broke contact in 45 of 48 cases. Three parties came back into sight before the three seconds elapsed. The harness used the raid input code with simulated key presses and aiming. Human input and live sound still need player feedback. A horse can obstruct the officer's view on a tight wagon turn and close-range musket smoke can fill part of the screen. Use **Tab** to see the firing line from above.

### Windows checks

All 87 portable programs and nine Unreal editor tests passed. The game reopened both West Hollow saves, the 30 standard headless checks passed and 14 further launches restored copies of the 28 previous 0.26.1 save slots. Four shortcut pairs passed [Test-WestStarts](../tools/Test-WestStarts.ps1) on an extracted copy. [Test-WarReplay](../tools/Test-WarReplay.ps1) reproduced each shortcut save and replayed the older campaigns. The development ZIP contained 92 files. The isolated 5.8 compatibility editor compiled the same sources. The packaged game uses 5.9.

The two encounters play out on the Alder Brook scouting trail. The battle at the fork starts with a scouting departure when Sawyer is available. His company can finish after you return. This build has no independent marching simulation across all thirteen colonies.

## Unreal 0.26.1 · West Hollow

For a quick test, launch **Try West Hollow.cmd** and press **Space**, then **V**. To see the consequences at home, open **Try Sawyer at the Depot.cmd** and send Daniel with bread with **7**. **M** shows who would leave your company. **Enter** signs the commission. Both profiles support **Shift + F9** to replay the earlier decision. [Windows controls](../production/Revolutionary/PLAY-WINDOWS.md)

### When can six people stop the wagon?

[BirchPlaytest](../tools/BirchPlaytest.cpp) runs 153 deterministic fights. All parties use cover. The delayed command pattern waits one extra second after each reload. The officer in the last column also fires accurately. Birch Bend tests nine firing distances from 9 to 24 metres. West Hollow tests the same distances except 24 metres because the party is already closer on arrival.

| Route | Party | Immediate volleys | Delayed volleys | Delayed volleys and officer fire |
|---|---:|---:|---:|---:|
| Birch Bend | 6 | 7/9 | 6/9 | 9/9 |
| Birch Bend | 7 | 9/9 | 8/9 | 9/9 |
| Birch Bend | 8 | 9/9 | 9/9 | 9/9 |
| West Hollow | 6 | 8/8 | 8/8 | 8/8 |
| West Hollow | 7 | 8/8 | 8/8 | 8/8 |
| West Hollow | 8 | 8/8 | 8/8 | 8/8 |

In 0.25 the six-person party using delayed volleys at Birch Bend lost all nine wagons. Now it captures at 12, 14, 15, 16, 17 and 18 metres. Keeping both officers close behind the logs lets the scouts reload in six seconds after a concealed opening. The other volleys still require nine seconds. West Hollow gives much more road after the ambush. These tests assume the party hides on time and do not estimate a human win rate.

### What happens on return?

- A local simulation of the controller keys covered 96 outings across two trails, four opening ranges, three party sizes, two control styles and two cargo plans. An eight-person party firing overhead at 16 metres left one scout trapped by the reserves. After steering around the end of that line all 96 returned, answered the depot petition and tested the lodge. [WestHollow.cpp](../production/Revolutionary/Tests/WestHollow.cpp) preserves the exact regression and checks 46 restores. The input harness bypassed physical devices and view projection.
- [Convoy](../production/Revolutionary/Tests/Convoy.cpp) checked 24 returns with manual steering, wounds and handoffs, 48 restores and 82,776 position samples. The officer can still briefly overlap the team on a sharp turn while the lead hangs slack.
- [HomeFront](../production/Revolutionary/Tests/HomeFront.cpp) passed 442 checks for the petition, aid costs, repeated responses and memory. The commission transfers Daniel, six volunteers and their ammunition to a real independent force. Cancel, sign, save, restore and a second signing attempt are covered.
- All 84 portable programs passed. The Windows package passed nine Unreal editor tests, 30 fresh headless launches, two additional West Hollow save and restore launches, and 14 launches on copies of all 28 previous beta save slots. A cross-compiler rounding difference in the old towing checkpoint is accepted within 0.0000000001 metres while preserving its exact bytes.
- [WestStarts](../tools/WestStarts.cpp) builds both shortcut profiles from live game actions. [Test-WestStarts](../tools/Test-WestStarts.ps1) verifies the normal and Ultra launcher flags and reopens both generations of both profiles with the packaged game. Repeating this on a fresh ZIP extraction left all four saves unchanged. [Test-WarReplay](../tools/Test-WarReplay.ps1) also regenerated the shortcut files and replayed the earlier campaigns.
- The editor archive matched 411 project inputs, including 55 imported assets. The Windows ZIP matched 84 files on extraction. The isolated 5.8 compatibility build compiled the same source. The distributed game targets 5.9.

The [render checks](PERFORMANCE.md) cover real graphics at scripted checkpoints. Audio and live mouse feel still need a player test.

## Unreal 0.25 · Birch Road

[Try Birch Road](../production/Revolutionary/PLAY-WINDOWS.md) starts with a fresh roll of six people. For a first run, hide at the log, aim at a guard when the wagon is about 15 metres away, fire, then reload. If you want to stay overhead, fill both spare places before leaving and call another volley when the scouts finish reloading.

### How much does timing matter?

[BirchPlaytest.cpp](../tools/BirchPlaytest.cpp) runs 81 scripted fights in [Test-WarReplay.ps1](../tools/Test-WarReplay.ps1). Everyone takes the same path and hides. The firing signal depends on the wagon distance shown on the HUD. The second and third columns of results allow one extra second after each reload. The last column adds a player who always aims accurately and reloads immediately. All distances are measured on approach.

| Party | Immediate volleys | Delayed volleys | Delayed volleys with officer fire |
|---|---:|---:|---:|
| Six | 3 of 9 | 0 of 9 | 9 of 9 |
| Seven | 7 of 9 | 4 of 9 | 9 of 9 |
| Eight | 9 of 9 | 9 of 9 | 9 of 9 |

The six-person party captured the wagon using volleys alone at 14, 15 and 16 metres. The other tested distances were 9, 12, 17, 18, 20 and 24 metres. The volunteers need nine seconds to reload. The officer needs four. The tight window for six people is a balance concern, especially for players who stay in command view. These are repeatable simulation outcomes. They do not measure human accuracy or enjoyment.

### Can the village use the cargo?

- All 81 portable test programs passed. [ScoutParty](../production/Revolutionary/Tests/ScoutParty.cpp) checks formation, both trails, wounds and returns. [WagonAmbush](../production/Revolutionary/Tests/WagonAmbush.cpp) passed 4,395 checks and [RaidCargo](../production/Revolutionary/Tests/RaidCargo.cpp) passed 5,692.
- [BirchInterface](../production/Revolutionary/Tests/BirchInterface.cpp) checked 39 paired restores, mixed bundles, towing, one-time delivery, building a lodge, a second departure, an escaped wagon, officer relief and forced withdrawal. An additional local simulation of controller key presses completed 48 trips with both load types and three party sizes. This bypassed the physical mouse, keyboard and viewport.
- Unreal 5.9 passed nine editor tests and 30 packaged Windows launches without rendering. The game closed while towing at tick 933. The next process loaded the trip, checked all four changes to village stores and raised the lodge by tick 1,368. Thirteen additional launches restored copies of the 26 previous 0.24 save slots. Their file hashes stayed unchanged.
- The extracted Windows ZIP matched all 75 original files. The eight older trial profiles and the two fresh launchers were checked separately. The editable project matched all 407 recorded inputs. The Unreal 5.8 compatibility build compiled the same 148 source files in isolation. Only 5.9 was packaged.

See [the rendered checks](PERFORMANCE.md) for the aiming, volley, haul and homecoming views. The test used silent playback. The route and escort are fixed. Art, animation, sound balance and combat feel still need player feedback.

## Unreal 0.24 · The Long Watch

Open **Try The Long Watch.cmd** for a fresh local profile. Use **P** from the title for the regular profile. [The controls](../production/Revolutionary/PLAY-WINDOWS.md) cover both views, the ferryman's route, the three works and **F6** for village management.

### Does the village change the fight?

[WatchPlaytest.cpp](../tools/WatchPlaytest.cpp) repeats four command patterns with three construction choices. Every case begins with Nathaniel at the post. The company is ordered to the same ground and takes the same approach to the crossing. The results below use the first ten attackers. Damage totals the health lost across the company. A soldier below 40 health cannot fight in this encounter.

| Player inputs | Field works | Result | Health lost | Incapacitated | Ammunition spent |
|---|---|---|---:|---:|---:|
| No fire | None | Breach | 415 | 5 | 0 |
| No fire | Rail | Breach | 121 | 0 | 0 |
| Volleys | None | Held | 375 | 5 | 24 |
| Volleys | Rail | Held | 98 | 0 | 24 |
| Volleys | Rail and lookout | Held | 80 | 0 | 24 |
| Volleys and five personal hits | Rail | Held | 58 | 0 | 20 |

These are reproducible scripted outcomes, with 980 restored states across 12 runs. They establish costs and consequences. A first-time player still needs to judge the controls, pace, difficulty and appeal.

### Verification

- All 77 portable programs passed. The new cases include 171 combat checks, 192 building checks, both paths through the ferryman's choice and 29 paired journal restores. Test runs also cover pause, switching officers, a mid-reload save, a lost encounter, a rematch and returning to the village.
- The isolated 5.8 editor module compiled from the same 139 source files. The Unreal 5.9 editor compiled and all nine engine tests passed. Windows Development packaging verified 393 source and asset inputs, then 44 packaged files. The release receipt SHA-256 is `fbb249ceae30d9ce7301dbdf0620b4b2036e2b441e7a37411b27460352f4428d`.
- All 28 packaged headless checks passed. The new pair saved Isaac Ward on tick 846 with 73 reload ticks remaining. A fresh process replayed the shot from the previous generation and compared both continuations on tick 926 after six volley shots. The same binary also ran 12 additional restores on copies of all 24 trial slots from 0.23. File hashes stayed unchanged.
- The 74-file Windows playtest ZIP was extracted and every digest matched. Six replay programs passed against the extracted beta, including the earlier eight trials and the new balance comparison. The Long Watch starts fresh with its own profile.
- The encounter uses 10 to 18 attackers, one approach, four stops, six speaking companions and recoverable injuries. The company formation and ledger persist across views. Rank musket poses and smoke depict a nearby firing party. The renderer approximates their individual poses. A rail provides directional damage reduction, with a central gap on the road. It does not turn the terrain into a new navigation mesh.

## Unreal 0.23 · A Winter Share

The trial follows Nathaniel Mercer from the defense and his Orchard backing through a second harvest decision at Mill Hollow. Open **Try A Winter Share.cmd** with **Shift + F9, 9, O, P** to choose or **F9, 9, O, P, 1, F** to recover a missed shipment. **9, O, P** reopens the result. The [player guide](../production/Revolutionary/PLAY-WINDOWS.md) describes the route, time and costs.

### What the simulation verified

- All 73 portable programs passed. [WinterInterface](../production/Revolutionary/Tests/WinterInterface.cpp) ran 1,152 checks on the desk and the economy, covering a one-person crop, a full crew, a rejected pledge, independent and home routes, November, late delivery, partial recovery and journal rejection.
- Keeping Ruth Bell's share on time raised Nathaniel from 81 to 86 loyalty. A home commitment delivered ten food to Alder Brook and brought support to 91, with Nathaniel at 78. Diverting a promised load home instead reduced his loyalty to 75. Completing the late share then raised it to 78. A refused pledge preserved the existing orders.
- One farmhand produced twelve food in 1775. After the first Mill delivery, five remained in the depot. The shortfall registered in November. The next spring, three workers planted using two actual food. Their September 1776 harvest produced 36. The second year's delivery recovered three loyalty. The test reloaded the story after each settled month.
- The new save layer begins only when the player decides. Legacy journal tests passed on twenty pre-pledge slots, and the native inspector accepted all 22 slots from the 0.22 executable. The schema and orders suites passed 251 and 344 checks respectively. Future outer or inner versions prevent overwriting both slots.

### Windows playtest

Unreal 5.9 compiled the editor and packaged Windows Development from 376 inputs with 55 local assets. The 5.8 editor compiled separately with all 127 files under Source byte-identical. The runtime checks used 5.9. All nine editor tests passed. Validation reported zero errors and warnings. The packaged executable passed 26 isolated headless launches, then restored eleven earlier save pairs in eleven more launches. The hashes of all 22 copies matched the originals afterward.

The eight-trial beta archive has 73 files. A clean extraction matched the originals. [TrialReview](../tools/TrialReview.cpp) replayed both winter starting points after 0, 10 and 60 seconds in the field, then verified the new planting in 1776. The primary winter pair holds a generation-one ALDER8 before any choice, then a generation-two ALDER9 following the first home delivery. The inspector accepted both. Previous trials, including both Fifth Wagon slots, passed on the same archive.

Use **tools/assemble_playtest.py** with the build, launch results and a fresh output path. Run **tools/Test-WarReplay.ps1** with **-Compiler**, a fresh **-OutDir** and the assembled game as **-TrialFolder**. Merge the test folder's **Bonus** contents into the game folder to add The Fifth Wagon. The packaged checks use dedicated profiles. Keep the archive for restoring the original trial saves. [Performance](PERFORMANCE.md) explains why no new rendering measurements are claimed.

## Unreal 0.22 · The Second Visit

**Try The Second Visit.cmd** opens a separate profile. Use **Shift + F9, 0, P, Enter** to make the offer, or **F9, 0, P** for the first refusal. Choose **1, Enter** to ask Nathaniel to stand behind the delivery. Use **Esc, H** to take the timber and funds to Alder Brook. Unload with **0, Enter**. See the [player guide](../production/Revolutionary/PLAY-WINDOWS.md) for the other choices.

### Local tests

- All 72 portable test programs passed. The initial meeting, first unloading, second journey and trust checks reuse the campaign simulation. The fixture has a commissioned leader and an 18-person company.
- [PromiseInterface](../production/Revolutionary/Tests/PromiseInterface.cpp) passed 741 checks covering the button targets, keys, receipts, all three original agreements, withdrawal with ordinary trade and one return of goods. Nathaniel's personal backing takes his loyalty from 89 to 81 and the town's support from 84 to 88 after delivery.
- [PromiseEconomy](../production/Revolutionary/Tests/PromiseEconomy.cpp) passed 118 checks. Both the general's consent and refusal were tested. A refusal leaves a local pledge available. Hunger can still prevent a signed deal. The general's answer records his consent and preserves the existing order.
- [PromiseJournal](../production/Revolutionary/Tests/PromiseJournal.cpp) passed 91 standalone checks and 191 with the 20 previous Windows trial saves. ALDER8 preserves the existing story inside the new ledger. Saves before the meeting keep their earlier version.

### Follow a pledge into September

This sequence uses the second-visit trial. For the first run use **F9, 0, P, 1, Enter**. Repeat on fresh loads with **2** or **G** instead of **1**, or press **X** to withdraw. Do not overwrite your trial saves between runs.

1. **Esc, H** starts the trip home. At Alder Brook press **0, Enter** to unload. Press **Enter** again if the pack has fewer than 40 food.
2. Press **Esc, 7** to open the War Council. This unlocks regional months. Close with **Esc**.
3. Press **8, Enter, 9, Q, Enter** to prepare the Mill trip and reserve plot 216. Press **8, E** and let the company walk there.
4. At Mill Hollow press **8, Enter, 9, Enter, F**. Let the crew finish the field. Open **9**, assign three people with **3** and plant with **Enter**. Advance four months with **Space** four times.
5. At harvest, press **O, 2, F** to give home deliveries priority and follow Thomas. Watch through the first arrival in Alder Brook.

[TrialReview](../tools/TrialReview.cpp) followed each response with reloads between stages and at 30-second intervals during freight. All four reached September with 36 harvested, 9 donated at Mill Hollow and 10 received on the first home delivery. Nathaniel retained 81 loyalty after his own pledge and 89 otherwise. Village support stayed at 88 after agreement and 84 after withdrawal. Isaac Ward remained independent and agreed to the request in this particular trial. Run this on the original trial files before using F5.

### The Fifth Wagon

[The seventh trial](FIFTH_WAGON.md) continues straight from Nathaniel's September branch. It saves the same campaign after four shipments in month 20 and again in month 91. With the first region selected, sending the fifth consignment immediately ended in independence and 64 control. A one-month delay ended in Crown victory and 58 control. Keeping the goods left 49 control. Both save generations passed all three choices after zero, ten and sixty seconds in the field. Each ending reloaded at month 96.

To reproduce the beta from a completed Unreal package, use **tools/assemble_playtest.py** for the six core trials. Run **tools/Test-WarReplay.ps1** with **-Compiler**, a fresh **-OutDir** and the untouched game directory as **-TrialFolder**. Copy the contents of **Bonus** from that new test directory into the assembled game folder. The bonus contains the launcher, instructions and two saves created through the story journal. Running the same test on the seven-trial beta compares both existing saves with the replay. Trial inputs are read-only. The ZIP containing the bonus has 70 files.

### Windows build

- The Unreal 5.9 editor and Windows Development package compiled from 370 project inputs, including 55 Unreal assets. The data validator reported zero errors and warnings. All nine editor tests passed. The Unreal 5.8 editor target compiled in a separate folder. All 122 files under Source matched. Runtime verification used 5.9.
- The packaged executable passed 24 isolated headless launches, including both generations of eleven stories. Ten more launches restored the twenty 0.21 slots and the copies kept their original hashes. No player saves were used.
- The extracted Windows archive matched all 66 source files in the playtest folder. [TrialReview](../tools/TrialReview.cpp) passed all six pairs, including 28 second-visit branches across seven delays. At 240 seconds the households had missed two meals. At 480 seconds the pack was empty and no pledge was charged. The 100-person Orchard replay still brought eight timber home over two trips.
- Rendering and frame timing for this update remain unverified. See [performance](PERFORMANCE.md). The playable area covers Alder Brook and the adjoining routes. The full thirteen-colony campaign and large battles are still in development.

## Unreal 0.21 · Orchard Ridge

Open **Try Orchard Ridge.cmd**. Choose **Shift + F9, 0** for the meeting or **F9, 0, R** to follow repairs. For a full approach from a new chapter, press **Enter, 0, Enter, E** in **Revolutionary.exe**. See the [player guide](../production/Revolutionary/PLAY-WINDOWS.md).

### Verified

- Unreal 5.9 compiled the editor and packaged Windows Development from 361 inputs, including 55 local Unreal assets. Data validation reported zero errors and warnings. All nine editor tests passed. A separate Unreal 5.8 editor build compiled the same source. Windows runtime tests are for 5.9. The source checkout corrects text encoding in Schemas/SCHEMA.md after packaging. The other 360 project inputs match the recorded package hashes, including all game code and content.
- 69 portable test programs passed. Orchard movement exercised 24 and 100 people, real positions, officer control, delayed orders, turnarounds, obstructions and return paths in 1,364,562 checks with 32 reopens. A separate comparison kept 72 prior Village and Story save pairs byte-identical.
- The economy suite passed 7,213 checks across three agreements. Local timber pauses while the Reeds are away. Empty packs leave the road open. The 1,561 interface checks used keyboard and mouse actions, recorded both generations and returned actual cargo to the town.
- The packaged game passed 22 isolated launches with ten save pairs. Nine additional launches restored 18 copied slots from 0.20 and left those copies byte-identical. All five trial folders passed [TrialReview](../tools/TrialReview.cpp) after extraction from the Windows ZIP.
- [RidgeJourney](../tools/RidgeJourney.cpp) made two return visits with an 18-person post-defense company, kept the commission and advanced the Council. A separately funded company reached its 100-person cap and made the trip twice. The test passed 253 checks and 35 canonical save reopens. The two runs each returned eight traded timber in addition to the unused supplies.
- A first render showed gray checkerboard tiles. The corrected build uses the instanced meadow shader. The new measurement check rejects the engine material usage warning and missing Orchard geometry.
- The new rendered tests checked the march, a meeting, the Reed crew at the blocked road and the reopened square. The frame budget held in 8 of 16 measured 1440p Standard views across the tested journeys.

### Current limits

This is a development playtest. The three connected places are fictional local communities. The wider war still uses regional decisions. Orchard trust records the agreement and has no later political event yet. The company carries the load. A separate cart experiment remains a CPU-only fixture. The standing cart serves Mill Hollow and its original recipients. The ridge uses existing character and foliage kits with temporary path surfaces. The complete thirteen-colony world, seven starts, 5,000-person battles and final art remain in development.

## Unreal 0.20 · A Cart for Two Towns

Extract the Windows game folder and open **Try Orders.cmd**. Press **F9, 9, O, F** to follow Thomas across the brook during the final 25 seconds of his westbound run. Use **Shift + F9** for the earlier September save and **9, O** to pick a priority. The [guide](../production/Revolutionary/PLAY-WINDOWS.md) covers the four trials and manual delivery.

### Verified in this milestone

- Unreal 5.9 compiled the editor and Windows development package. Data validation finished with zero errors or warnings and nine editor automation cases passed. All 349 original inputs matched both the isolated snapshot and the editor archive, including 55 imported assets. The matching 5.8 editor module compiled separately. The runtime checks used 5.9.
- The package passed 20 isolated process launches including nine two-slot pairs. Eight more launches restored copies of 16 earlier 0.19 saves with no byte changes. The extracted Windows ZIP contained 60 entries. The read-only [trial reader](../tools/TrialReview.cpp) reopened all eight trial slots from that archive. Both orders slots reached the same account after five food arrived locally and four at Alder Brook.
- All 66 portable suites passed. The 60,488-check economic test split 36 grain into 14 for the town, 14 for Mill families and eight travel rations. The Mill missed no meals during the run, against nine without orders. A refusal returned the payload and suspended repeat offers. The journal suite passed 21,289 checks with four replays. The inspector passed 435 order checks across 14 fixtures and 251 legacy checks. The release harness passed 28 tests with the Blender kit.
- [OrdersSeasons](../tools/OrdersSeasons.cpp) passed 81,889 checks with five disk reopens. Isaac Ward received four food in the first year and eleven in the second. Changing priorities after departure preserved the original recipient. Advancing the Council with a loaded cart retained the year credited on arrival. Loading the earlier season removed future inventory and receipts. The previous campaign and route tests passed 1,897 and 790 checks respectively.
- Four rendered freight checkpoints verified the held book, five food for families, four food on the bridge and an empty return. The [performance record](PERFORMANCE.md) includes all seven runs. The [private Spawn version](SPAWN_STATUS.md) has separate controls and acceptance evidence.

### Limits

Thomas moves to the depot immediately when reserved. His walking pose does not always grip the handles. Arbitrary player positions can overlap freight. The register column headings are slightly offset. The eight-food threshold is checked at departure and local meals continue in transit. A small remainder can make the next delivery inefficient. These are prototype visuals and a local campaign. The full thirteen-colony terrain, historical campaigns, family progression, individual encounters and 5,000-person battles remain unfinished. Orchard Ridge experiments are outside this build.

## Unreal 0.19 · The First Harvest

In the extracted Windows folder, **Try Harvest.cmd** starts an isolated trial. **Shift + F9** loads May with two food already spent on seed. Press **9**, choose one or three hands, then use **Space** four times to reach September. A full, fed summer produces 12 or 36 food. **F9** resumes a different moment with the first 12 food already rolling toward the depot. Use **9** to check the stores, **F** to watch and **9**, **C** to collect when it arrives. The [player guide](../production/Revolutionary/PLAY-WINDOWS.md) covers the full story, returning food, the earlier trials and the risk of saving over a trial.

### What the tests established

- The 5.9 editor compiled, ran data validation and passed nine automation cases. Win64 Development produced 44 game files. The editor archive contains all 338 verified inputs including 55 imported assets. The separate 5.8 editor compile used matching C++ sources. Windows play and rendering used 5.9.
- [Test-Workforce.ps1](../production/Revolutionary/Tools/Release/Test-Workforce.ps1) started 18 isolated package processes, including eight write and restore pairs. Seven more restores read copies of the 0.18 pairs. All fourteen original hashes matched after replay. Both harvest slots reached the same final game state with 12 food collected and a single paid return.
- [Test-Portable.ps1](../production/Revolutionary/Tools/Test-Portable.ps1) ran 62 C++17 suites. SeasonFarm passed 29,440 checks, FarmTraffic 4,562,387 and HarvestInterface 785. Restoring each of 360 remaining journey ticks credited the depot only on arrival. The time cursor also advanced from live play across a month boundary. Releasing and rehiring three hands mid-June reduced the season from 36 to 24.
- [Test-WarReplay.ps1](../tools/Test-WarReplay.ps1) ran 1,897 campaign checks with 122 disk reopens and [FarmRoutes](../tools/FarmRoutes.cpp) ran 790 checks with 215 in-memory journal restores. The five sites each went through five supply plans. All fifteen adequately stocked routes reached the end of the six petitions and harvested 36 food. Ten deliberately short routes ended the first defense in occupation with seed payment preserved. The inspector passed 251 regression checks, and the 28 release-tool tests ran with the Blender kit. The archive check read all six packaged trial slots.
- [Performance](PERFORMANCE.md) covers 20,693 sampled intervals across 7 offscreen D3D12 runs. The 18-member harvest scenario places a real field, two builders, three named workers, summer crops and a moving autumn cart. Separate runs cover the 24-member road trip, an officer walk and the live crossing encounter. Two Ultra crossing runs missed their required worker state because recovery came early. Their original timing lines remain in the frame archive. The third 4K crossing screenshot shows the first quarter second after victory.
- [Spawn](SPAWN_STATUS.md) is a separate private development implementation. It passed 49 isolated player checks and nine CPU suites from the extracted archive. Fresh profiles were verified. A real old-player reconnect remains open.

### Scope

Players can fund one regional holding among five sites. The original village farms retain their own production. The Council calendar opens after the six petitions, and it stops at the war verdict. Local construction, hunger and cart travel need live village time. Field hands take up their starting positions when dispatched. During the journey the farm shortcut can cover part of a right-hand wagon hint. The controls remain accessible. The cart delivers to the Mill depot, and the player chooses when to bring the food home. Standing harvest orders and autonomous contracts remain in development. The seven strategic regions still extend beyond the traversable terrain. The game has abstract crossing encounters, partial family progression and prototype art. Individual combat, the continuous thirteen-colony map and large-scale battles remain unfinished.

### Build identity

| Artifact | SHA-256 |
|---|---|
| Input manifest | 372de47a5236309da97bb5c1ecbddf547adc9653ab5bc46688d747b5e44d4f7f |
| Build receipt | 583792725aa6830f5ab4d1f85375daca0366a7fb685bb3fa718addbaf35ffd0d |
| Windows ZIP, 57 verified files | 5aacb581c9766820c9238225afff8fbb41c407eeafc02658e15ac2269202f705 |
| Unreal editor project ZIP | 14dd320bbd72ba3a9df0b0c1b459172e46839328a07f2ea1256c68b75d656dfe |
| Offline field guide | 3348a23f2591ca05b8dc4d9878e1421d0856fb8b8bd2991634d489196e74b43e |

## Unreal 0.18 · Mill Road

The Windows Development game starts at Alder Brook. Press **Enter, 8, E**. The camera follows the same company across Morrow Crossing and into Mill Hollow. Press **8, Enter** with the band at Ruth’s store. Choose **H** while the book is open, wait for the return courier and march, then **8, Enter** at the home receiving yard. A trade takes four carried food. The twelve timber and eight funds become village property only once the load comes home. The [controls](../production/Revolutionary/PLAY-WINDOWS.md) cover both trial profiles.

### Reproduction and observations

- The 5.9 editor compiled and validation reported zero errors. Nine automation cases passed. Win64 Development produced 44 original package files. The editable archive has the 328 original inputs, including 55 imported assets. Its check compared both the isolated project and local source with the build manifest. The separate 5.8 editor target compiled from matching source. This build did not exercise the 5.8 runtime.
- [Test-Workforce.ps1](../production/Revolutionary/Tools/Release/Test-Workforce.ps1) ran 16 package processes under one isolated profile. Two smoke checks and seven write/restore pairs included both council and travel. Six additional restores used copied 0.17 saves. All twelve older files retained their original hashes.
- [Test-Portable.ps1](../production/Revolutionary/Tools/Test-Portable.ps1) ran 59 C++17 suites. MillRoad passed 13,567,996 checks over 25 and 100 people, including the bridge, off-axis orders, a blocked doorway and a detached officer. These are CPU movement tests. MillTrade passed 15,635 checks. MillTimeline passed 3,088 checks and ten disk reopens, including a calendar change on foot, a paused arrival and a rollback. MillInterface took two completed deliveries through the same keys used in the player.
- The Python inspector and canonical native decoder passed 251 reference checks and nine road and Council checkpoints. The release tools passed all 28 tests with the Blender kit present. [Test-WarReplay.ps1](../tools/Test-WarReplay.ps1) covers 1,897 campaign checks and 122 disk reopens. TrialReview read both extracted pairs, compared the first exchange with the later paid slot, delayed a trade an additional fifteen seconds and completed the return. The two War Council trials reached 49 and 64 Massachusetts control.
- The [performance report](PERFORMANCE.md) covers 29,253 frames in eight offscreen D3D12 runs including the slow first road sample. In the Unreal capture, 24 members travel on one map, a lieutenant walks in first person, three visible pack models change with the load and the book shows one receipt. The 25-person crossing is a separate live sequence. Screenshot, model and log checks verify the outcomes of automated input. They do not establish long unscripted play or a manual keyboard test.
- [Private Spawn](SPAWN_STATUS.md) uses M. The prior graphical revision passed 28 checks over 151.8 simulated seconds. The last wording changes passed remote compilation and CPU checks. No public version changed.

### Scope

The eastern settlement has five buildings, four named residents and shared food, timber and cash. Its jobs are fixed and it has no placement tools yet. One narrow road connects two communities. The geometry and camera share a grade and the distant residents appear by proximity. There is no continent-scale streaming system yet. A trade load belongs to the company. Visible packs illustrate the ledger, without simulating separate dropped parcels in Unreal. The regular village wagon still serves the original camp. Regional war turns are strategic. The wider world, full family progression, individual combat, large battles and realistic final art remain unfinished.

### Build identity

| Artifact | SHA-256 |
|---|---|
| Original project input | `043cc7491658856963b2290c344887de52c424645cedbc5abca5031247501d28` |
| Release receipt | `ffedafbea56e22602f49316f113127bd2a581b959aff9160248f9390fd70f08b` |
| Windows ZIP, 54 verified files | `fa794caaee25ede1d5e9c46db229decd2e4054d9ef34debcb49688f6fbe1aff7` |
| Unreal editor project ZIP | `69a262eb8ae2c972b4db2963f804faf0ead5cad6d4d9ae11d69b56bbc5f6d938` |
| Offline field guide | `5987bfc3aa11dc349ea4a0fe56698bd0326375022dd6ebc978beaaa732b8f983` |

## Unreal 0.17 · The Sixth Wagon

**Playable in the Windows game.** Resolve all six petitions and press **7** to call the War Council. Village labor, supplies, political decisions and the people entrusted to independent command affect the regional outcome. **Esc** returns to the same village. Both outcomes leave the village playable. See the [player guide](../production/Revolutionary/PLAY-WINDOWS.md) and [frame measurements](PERFORMANCE.md).

### Play the deciding shipment

The packaged trial uses a separate profile containing the two records generated by the packaged WarSave test. Open **Try War Council.cmd** from the extracted player folder. Use **Shift + F9** and **7** for the earlier decision, or **F9** and **7** for the later decision. In either case, use **Space** 25 times and **Enter** once to close the remaining 76 months.

| Branch from January 1777 | Town food | Town funds | Massachusetts control in May 1783 | Secure regions | Result |
|---|---:|---:|---:|---:|---|
| Keep the final shipment | 76 | 43 | 49 | 3 | Crown victory |
| Dispatch 40 food and 20 funds | 36 | 23 | 64 | 4 | Independence |

The initial six petitions, 18 personal members, seven people under Isaac Ward, relief policies and first five consignments are identical. The later slot holds one outstanding shipment. The two branches diverge before the final decision in month 96. End dates are simulated. The **deliveries** line on the final screen covers the latest advance. It can show zero even when previous deliveries determined the outcome.

### What was tested

- Win64 UE 5.9 Development completed all nine Unreal automation cases, including WarCouncil. The editor bundle contains the same 318 inputs checked before release, including 55 imported assets. The isolated build also injected the release smoke source. The Windows package matched all 44 files from the artifact manifest. The final ZIP contains 51 entries with the guide, four launchers and two trial saves.
- Nineteen isolated 5.9 process launches passed. Two smoke runs, six paired save and restore scenarios and five restore-only runs using ten earlier 0.16 files covered Council, construction, family leave, residents, the house and the working village. Every earlier file retained its SHA-256 hash. The Council pair reproduced both endings across processes using the current and previous records. A separate read-only native runner checked the two trial files under the ordinary slot names. These tests used the real journal, player state, key dispatcher and rendered book. They did not drive physical keyboard input on the user's desktop.
- UE 5.8 compiled the editor module in an isolated project with identical native sources. This checks compilation only. The player and renderer evidence here belongs to UE 5.9.
- All 55 portable programs passed. The new suites checked 2,407 strategic rules and scenarios, 2,370 interface conditions and 71 journal checks in their default invocations. The 28 release tests passed. The content validator exercised 384 opening budgets and 120 control cases and rejected 20 mutations. The inspector passed 251 schema checks including repaired-checksum corruption.
- After a month of regional support, readiness could exceed a wounded company's actual mean health. The original reproduction lost save validity at month six. The corrected path reconciles readiness at each regional boundary. Eight consecutive saved months reloaded correctly across manual and elapsed-time advances. A separate test of the prior slot sent the sixth shipment manually. The resulting campaign, the later slot and uninterrupted play each produced the same 6,750-byte final story.
- The [longer replay](../tools/Test-WarReplay.ps1) passed 1,897 checks and 122 disk reopens. It covered both withdrawal and occupation, construction with four residents, Enoch's commute, recruitment and a later lost defense. The loss lowered regional control from 76 to 52 and held a paid consignment. Retaking the crossing and reopening the road delivered it once. After both starts, live controls reached both campaign endings. The underlying village stayed unchanged during explicit Council summaries and resumed after leaving the book.
- The packaged offline field guide uses 12 original 3840 × 2160 screenshots from the Windows package. Embedded files were byte-checked against their originals. Desktop and mobile checks at 1,194 and 390 CSS pixels exercised all 12 steps, arrow navigation, the two-ending slider and the source image dimensions. [Gemini review](NEON_REPORT.md) and [private Spawn tests](SPAWN_STATUS.md) have separate evidence.

### Boundaries

The new journal keeps one ordinary chapter and one strategic ledger under ALDER3. The existing ALDER1 and ALDER2 chapters remain readable. Across 15,118 timed intervals in seven runs, the 1440p Standard mean was 80.8 FPS. All 28 view windows across settings missed the p99 frame-time target under heavy shared GPU load. Explicit turns do not run a month of local village production. The home economy continues in local play. Buying or recruiting uses actual stocks. The crossing has a physical wagon and the regional shipments have a timed ledger. The seven regional districts do not yet have connected playable landscapes. The crossing is a small abstract encounter. A regional ending does not establish a finished historical campaign, full family succession, individual combat or 5,000-person performance.

## Unreal 0.16 · Faces in the Ranks

This is a Windows development build and a separate playable [War Council](../production/CampaignLab/README.md). The Unreal chapter still ends its petition sequence at six. The companion can import that state and run a seven-district strategic campaign to either ending. The native village keeps running on its own. There is no live two-way time or cargo exchange yet.

### Chapter and company

- Start a new chapter, accept the proposed house with **4**, **Enter** and let the roof go on. Choose Enoch Pike through **L**, send him to the first farm with **Enter**, and use **F** to follow. Reopen **L** and press **R** to review the vacancy. Confirm with **Enter**, follow in ranks with **F** and order the company toward the crossing with **C**. [All controls](../production/Revolutionary/PLAY-WINDOWS.md)
- The packaged household run kept resident 73 and member 25 together through the order and a memory save and reload. The register shows 75 village hands and 25 in the company. Independent service and death remove personal follow access. The role restriction on first-person control remains in place.
- A separate packaged cast test restored two stories in sequence. Member 25 was first Enoch Pike and then Reuben Fiske, residents 73 and 75. Both selected the correct mesh. The [editable cast](../art/characters/README.md) has five 22-bone profiles with two detail levels each. The people remain stylized.
- New companies travel in ordered files. Early stress runs stalled after an officer left with seven people. Keeping each remaining member in a stable file resolved the tested jams. The final CPU solver passed 65,416,368 checks with redirects and return orders, including transfers from 60 to 53 and 100 to 93. In these measured paths swept center spacing reached a minimum of 0.600 m. Pairwise checks limit scaling. An older formation in a different traffic fixture still allows two members to get about 0.018 m apart. Crew clearance in that fixture was at least 1.105 m. The courtesy displacement is visual only.
- All 52 portable programs passed, including 3,504 service checks, 26,587,288 yard traffic checks and 273,612 crossing checks. Stress covered 634,130 ticks, 7,680 actions, 41 commissions, 560 restarts and 1,120 rejected corruptions. An additional crossing comparison replayed 169 scenarios. These checks do not establish large-battle performance.

### Save compatibility and releases

- New villages use version 10 and a formation record. Older chapters keep their previous layout. The ALDER1 and ALDER2 chapters and RVSL1 envelope remain supported. The schema suite passed 245 checks. A separate FormationCodec invocation with the ten previous-build records passed 5,908 checks and included 240-tick replay comparisons.
- Unreal 5.9 passed eight engine tests and packaged for Win64. All 44 packaged files were checked against the artifact manifest. The player folder adds three launch choices and the guide. The editor bundle verifies 309 project inputs, including the imported assets. The 5.8 compatibility editor target compiled from matching native source. The 5.8 editor and player were not run.
- Seventeen isolated 5.9 launches passed. These covered chapter and cast smoke tests, paired save and restore processes for the yard, family leave, residents, house and worker travel, then five restore launches against copies of the two-slot 0.15 samples. All ten prior files retained their original SHA-256 hashes. No personal save directory was used.
- The release suite passed 28 tests. The campaign content validator checked 384 budgets and rejected 20 mutations. The [timings](PERFORMANCE.md) cover nine additional offscreen runs, 36 view windows and 47,334 frame intervals. All 16 Standard 1440p views met the 16.67 ms p99 target. At 4K Ultra the approach, lieutenant and withdrawal missed it. These are short sessions with a small company.
- The offline field guide contains 16 original 3840 × 2160 frames and one older portrait for comparison. All embedded hashes were verified. A browser pass checked navigation, slider and image selection at 1,194 and 390 CSS pixels. The final guide changes only the march caption and title from that pass.

### Playable War Council

The companion uses the native story decoder and an independent save namespace. The prepared start runs the six-petition game dispatcher. Starting with your own file requires a settled defense, a free village and all six answers. The Council freezes local time, subtracts each shipment from the actual copied inventory and records that revised chapter alongside cargo and independent leadership. Every numbered save creates a new file. The Unreal chapter files remain untouched.

- The strategic core passed 10,039 checks. Its rules were exercised across all seven region identities. The playable handoff is Massachusetts only. The bridge replayed all 128 combinations of the six binary decisions and the two recruitment routes, including 64 without a general.
- The recovery suite passed 78 checks. It covers recapture after withdrawal or occupation, a resolved loss, refusal during a rematch, high stock, duplicate dispatch and impossible shipment origins or durations. The compiled companion refused ten unfinished packaged player fixtures without changing them.
- Prepared chapter tests started with 276 food, 125 timber, 143 funds, 18 personal members and seven people led by Isaac Ward. Remote investment then relief reached independence in May 1777. Leaving the districts alone led to Crown victory in October 1777. Both outcomes were replayed with the executable extracted from its ZIP.
- A tighter scenario restored all 96 months. Five home consignments produced Massachusetts control 49 and a Crown victory. A sixth consignment at month 20 raised that result to 64 and independence. Asking Ward to remain home every month changed that supported result to 46 and a Crown victory. The dates and balances are simulation examples.
- Full historical campaigns, travel between settlements in the 3D world, coordinated production throughout the war and thousands of concurrent soldiers remain unverified. [Spawn](SPAWN_STATUS.md) is a separate development game.

## Unreal 0.15 · The Timber Yard

### One delivery, one working family

In a fresh chapter, build the suggested home, wait 60 simulation seconds, then choose the timber yard to the east. Gideon Wheeler and Daniel Avery take 25 timber from the store. The treasury pays 15 funds. The 29.708 m route has four waypoints. It takes 661 simulation ticks to deliver the timber and 600 more to lay the foundation and raise the frame. Plot 8 opens after 63.05 seconds. The desk rounds up to 64 seconds. A west-side delivery on the initial map took 314 ticks before construction.

The [journey test](../production/Revolutionary/Tests/YardJourney.cpp) resumes two generations of the same site, one in transit and one under construction. Both finish on tick 2,461. The new plot starts with four vacancies. Enoch Pike, resident 73, reaches his assigned job. Reuben Fiske, resident 75, fills in during paid leave. Enoch returns to his own job on tick 5,776. The [player guide](../production/Revolutionary/PLAY-WINDOWS.md) gives the input sequence.

The [combined test](../production/Revolutionary/Tests/CombinedYard.cpp) interrupts a delivery with a defense. The cart keeps all 25 timber and resumes. In a second defense, the staffed yard produces 5.400 more timber than the vacant yard in 45 seconds. Both branches reach 98 progress and a peak of ten ready allied guards. Recruiting Enoch leaves the position open and preserves his history on company member 29. This is one controlled comparison. It does not establish campaign balance.

### Coverage and limits

| Check | Observed result |
|---|---|
| Portable C++ | All 49 programs passed. YardTests passed 3,395 checks, YardInterface 215,978 and CombinedYard 2,810. The interface cases include survey cycling, pointer placement, invalid sites, closing a book early, staffing and saves. |
| [Site sweep](../tools/Test-Yards.ps1) | Two grids of 3,600 points. The one-metre grid offered 14 possible centers for one yard in a fresh village and four after the suggested house. 2,610,914 checks, 112 canonical save round trips and 19,506 sampled crew placements. No static placement issues found. |
| [Frontage](../tools/Test-Frontage.ps1) | 160,964 assertions, 50,689 save round trips, 372 chapter completions and 42 near-capacity building sequences. |
| [Households](../tools/Test-Households.ps1) | 45,217 geometry checks across 555 homes. Replay covered 24,619 checks, 227 mutations and 303 canonical restores. |
| Schema, campaign and packaging | 238 schema checks, 384 opening budgets, 20 rejected mutations and 28 release-tool tests passed. |
| Unreal 5.9 Development on Windows | Eight automation passes with no failed or warning results. 303 original build inputs, 53 imported assets, 44 verified runtime files. Smoke and cast launches plus five separate save and restore pairs passed in an isolated profile. Four further launches restored copies of all eight 0.14 slots. All eight file hashes stayed intact. |
| Unreal 5.8 compatibility | The editor target compiled in an isolated project with byte-identical game source. Runtime checks were on 5.9 only. |

The [traffic test](../production/Revolutionary/Tests/YardTraffic.cpp) passed 13,293,646 checks with 24 and 25 members, with and without a new house. Personal company figures make room for the delivery when rendered. This adjustment excludes the controlled officer, leaves saved positions unchanged and cannot prevent collisions during officer control. All distances here measure horizontal separation between the centers of people. The smallest observed distance from a company member to a builder was 1.105 m. The largest step was 0.210 m in one 20 Hz simulation tick. In the 4K departure view, the nearest of the 24 company members was 2.551 m from a builder.

**Known movement defect.** The standing formation held 1.24 m spacing. During the march to the crossing Nathaniel Mercer and Caleb Warren passed within 0.018 m of each other 8.35 seconds after the order in all twelve moving cases. Compressed rows can also settle 0.55 m apart. The traffic check prevents the yard adjustment from creating new close pairs or worsening gaps below 0.70 m. The underlying march still needs collision-aware movement and replay tests.

A separate local prototype queued adjacent files into three columns. Across the same twelve outward marches, it measured at least 0.600 m of horizontal center separation through each step and completed arrival in 163 ticks. The next step after reloading the stored positions matched exactly. This experiment is excluded from the Windows build and its performance numbers. It still needs tests for larger rosters, changing orders, possessed officers and actual battle results.

### Assets and presentation

The [Blender generator](../art/timberyards/README.md) produces the open frame and finished shed. Two generations matched across 56 decoded arrays and both 2048 × 2048 maps. The [five imported assets](../production/Revolutionary/ArtPipeline/TimberYard/README.md) include two meshes with two detail levels each. The frame has 2,180 and 588 triangles with four collision hulls. The shed has 23,488 and 2,610 with eight hulls. The two builders work at benches during construction. The staffed yard uses the existing civilian skeleton and shared face. A separate two-head Blender study remains outside the game.

The [performance report](PERFORMANCE.md) covers nine packaged runs, 36 timed windows and 16 distinct Ultra views. Captures checked the two construction meshes, the eight campaign illustrations, working residents and switching from command to Nathaniel and back. The earlier empty HUD actor warning was absent. An engine toolset warning about PerfToolset.CsvProfilerToolset remains. Frame timings came from the game's own sampler.

The [Spawn development game](SPAWN_STATUS.md) has three surveyed sites and a separate implementation. The official player passed 41 checks with nine captures. Those tests skipped sections of construction and travel. CPU tests covered 21 complete yard journeys across seven starts. Live reconnect is unverified.

Build input SHA-256 is `d26eccd6b3745ae7df390879a6621fe8a42026901bacaf516f544c8d766855e9`. The separate local completion receipt has SHA-256 `ce0f5fd41d794377c02f80d8f6467795c1c6be400a84a6a9a4a1a9a8c41bcc71`.

## Unreal 0.14 · A Call Home

Build the suggested house with **Enter**, **4**, **Enter**. Give the crew a minute. Open the register with **L**, assign Enoch Pike to the first farm with **Enter**, then follow him with **F**. Let him reach the field before pressing **U** in command view. Choosing **2** spends two food and eight funds. Follow Reuben Fiske with **G** from the request. Use **End** twice while following for a portrait. Check the farm in **J** before and after arrival. After the home visit, check **U** and **I** for the outcome and history.

| Check | Observed result |
|---|---|
| Care and work | 44 portable C++17 programs passed. CareTests covered 4,424 checks in the standard run and 4,628 with older saves. CallPage passed 166,418 keyboard, pointer and layout checks. |
| Family journey | The replay tracked worker 73, relative 74 and substitute 75 through 1,790 travel ticks and 600 ticks at home. Cover was productive for 559 ticks during the visit. A missing worker in the scene and a forecast that counted expired cover at the production boundary were fixed and retested. |
| Build | 8 of 8 Unreal 5.9 automation tests passed with no warnings in those tests. Windows Development packaging completed. The 5.8 editor target compiled from matching source. No 5.8 play session was run. |
| Persistence | Ten isolated 5.9 game processes passed startup, cast and four save/restore pairs. The care test wrote both outbound and returning generations. The last save was at tick 3,673. Both histories converged at 4,485 under a new process. An eleventh run read copies of two 0.13 shift saves. Both hashes stayed unchanged. |
| Data | 171 schema checks, 28 release tests, 384 campaign opening budgets and 20 rejected mutations passed. Village 8 adds the CARE record only when needed. |
| Construction | The final site sweep passed 160,964 assertions, 50,689 save round trips, 372 chapter completions and 42 near-capacity sequences. The household sweep passed 45,217 geometry checks across 555 homes plus 24,619 replay checks with 227 mutation attempts and 303 canonical round trips. |
| Next workplaces | [The CPU pilot](../tools/Test-Placement.ps1) passed 298 assertions over 21,600 site checks. It identified two viable timber yards. Farm approaches still need to respect fences and planted beds. The pilot does not add a build command. |
| Art | Blender verified twelve reimports and the editable scene. The new civilian uses 22 bones and two mesh detail levels. The packaged scene found the tilled material on two farms, 34,079 woodland instances and all seven campaign paintings. See [visual review](NEON_REPORT.md). |
| Rendering | Nine measured packaged runs covered 36 views. The offline guide embeds all 16 original 4K Ultra frames and one prior image. Navigation, keyboard input, comparison controls and layout passed at 1,194 and 390 CSS pixels. See [measurements](PERFORMANCE.md). |
| Spawn | [The separate development game](SPAWN_STATUS.md) passed 2,096 family checks and 50 in-game checks across four isolated sessions. Tests with full travel times ran offline. Returning to a live session with the same identity is still unverified. |

The 5.9 package receipt has SHA-256 `01126c92ca32f89677aec65999dadcfc6836d389217e58ef152e6b49f463587f`. Its 283-file input manifest has SHA-256 `1f65ce0ba1123a22b241eca8f2ec1602641b0fa0cec9855b977b036423ec37e8`. The receipt covers packaging. The runtime checks above ran separately. Use [the project instructions](../production/Revolutionary/README.md), [controls](../production/Revolutionary/PLAY-WINDOWS.md), [site sweeps](../tools/Test-Frontage.ps1) and [household replay](../tools/Test-Households.ps1) to reproduce them with fresh output directories.

The packaged logs still report a missing actor class during startup and an invalid list for PerfToolset.CsvProfilerToolset. The game mode supplies a null HUD class and the engine attempts to spawn that class. The custom interface and the separate frame recorder both operated in every measured run. Removing the redundant HUD request and checking the profiler registration are follow-ups.

This chapter has one family request, shared faces and a small crossing encounter. The close camera can expose stiff hands and tool contact. Larger battles and continuous travel between colonies remain outside these measurements.

## Unreal 0.13 · A Day’s Work

Enter Alder Brook. Press **4**, then **Enter** with the mouse still. Wait for the house to finish. Use **L** to select Enoch Pike, **Enter** to have him take over a seat at the first farm and **F** to follow him. **End** switches to the close camera and **F10** hides the interface. In **J**, the third seat is reserved while he walks. Confirm the plot rises from 0.44 to 0.66 food per second when he arrives. Move him to a different trade or enlist him and watch the farm lose that contribution.

| Check | Result |
|---|---|
| Village | All 41 portable C++17 suites passed. They include 1,051 production checks, 27,076 Work Book checks, 985 camera checks, 52,002 motion checks and 126,454 route checks. Three saved commutes covered 420 on-site ticks and the workshop cart bonus. |
| Construction and labor | 160,964 site assertions, 50,689 save round trips, 372 complete chapters with resupply and 42 near-capacity cases passed. Household checks covered 45,217 geometry assertions across 555 homes and 24,619 state assertions including 227 mutations and 303 replays. |
| Compatibility | All six previous packaged save fixtures replayed in the portable tests. Keeping the original cart arithmetic during construction resolved a rounding discrepancy across compilers without loosening the validation tolerance. The 154 schema checks, 384 campaign opening budgets, 20 rejected mutations and 28 release-tool tests passed. |
| Windows | Unreal 5.9 passed all eight automation tests. The 272 input hashes matched the staged project. The game archive has 44 files before adding the three launchers and guide. Unreal 5.8 compiled the editor target separately with all 74 source files matched. Runtime testing used 5.9 only. |
| Restart | Eight isolated packaged launches checked village logic, the cast, and separate home, workforce and household save/restore pairs. Construction continued from tick 467 to a finished home at 1,200. Civilian 73 returned as company member 25 at tick 1,267 with two hands on the farm. A separate launch restored both prior 0.12 workforce slots without changing their file hashes. |
| Art | The [woodland set](../production/Revolutionary/ArtPipeline/Woodland/README.md) supplies eight original meshes including the crop. The editor bundle contains 46 Unreal assets. The Blender archive contains three editable scenes and 13 FBXs. Six campaign images loaded. The [art report](NEON_REPORT.md) records the new painting and visual review. |
| Runtime | Nine primary D3D12 runs covered 16 Ultra 4K, four Standard 4K and 16 Standard 1440p views. Two further crossings investigated a 207 ms frame. See [frame times and memory](PERFORMANCE.md) for the original and repeat results. |

The 5.9 Development package receipt has SHA-256 `8fe302c21f3732df1186e3e8a992768c595df7ecebd5181c76c3782d4e27dc47`. Its input manifest has SHA-256 `28ae9944b89ce4bba32fadc737af00b236004ddc96e684b9554563f8f7557e44`. The receipt covers packaging. The separate launches and capture runs supply the runtime evidence.

See [Windows controls](../production/Revolutionary/PLAY-WINDOWS.md), [reproduction steps](../production/Revolutionary/README.md), [household tests](../tools/Test-Households.ps1) and [site tests](../tools/Test-Frontage.ps1). Use fresh output folders. The [Spawn prototype](SPAWN_STATUS.md) uses its own runtime and tests.

The current chapter covers one village and a short crossing. Remaining work includes tool contact with leaves, longer interactive frame-time checks, and the larger campaign. These results cover the current local population only.

## Unreal 0.12 · The People Next Door

Build a home with **4** and **Enter**. Open the completed house with **L** or a click. Choose Enoch Pike and assign him to the farm. Follow him with **F**. Reopen the register and use **R**, then **Enter** to offer a place in the company. Check the roll in **P** and the vacant farm seat in **J**.

| Check | Observed result |
|---|---|
| Portable C++17 | All 36 suites passed. The new tests include 126,454 movement checks, 33,541 interface checks, 86 roster checks and 63 upgrade checks. |
| Older chapters | The original 0.11 Village, ALDER1 and ALDER2 completed-home fixtures upgraded. The 154 schema checks include native rejection of corrupted records. The campaign suite covered 384 opening budgets and 20 rejected mutations. |
| Site sweep | 160,964 assertions, 50,689 save round trips, 372 completed chapters and 42 near-capacity sequences. The same example closed at 25 without resupply and 84 after the camp visit. |
| Household sweep | 45,217 geometry checks across 13 layouts, 555 homes and 2,220 resident cases. A separate 24,619 checks covered 227 mutation attempts and 303 canonical replays. |
| Packaging | 28 release tests, 8 Unreal 5.9 automation tests and a verified 44-file Windows Development archive. |
| Restart | Eight isolated packaged launches checked village logic, the cast, and three pairs of save and restore runs. Both resident generations matched. The older one restored a worker in transit. The newer one restored civilian 73 as member 25 at tick 1,267, with 75 civilian workers and two at the farm. Both prior 0.11 workforce slots loaded without changing their hashes. |
| Compatibility | The 5.8 editor target compiled in a separate folder with all 71 source files matched. Only 5.9 was packaged and exercised at runtime. |
| Graphics | Ten D3D12 runs produced 24 native 4K and 16 native 1440p views. The gallery contains 20 distinct Ultra scenes. Five campaign illustrations loaded, including the shared front-step painting. The [performance record](PERFORMANCE.md) covers frame intervals, GPU load and working memory. |

The final Unreal input contains 262 files, including 45 imported assets. SHA-256 of input.json is 0173a937420b86831f31c90cdf7dcc62fa1c246a94a481829b91c0ebea0bf8ac. The Windows ZIP contains 48 verified entries and has SHA-256 9e872b10d3499dea46448dc2678014a2f3f17a36fc278fb1ce62cf1fe53e6c67. The private editor ZIP contains the matching editable project. The unchanged 0.11 Blender source kit supplies the imported geometry.

Run [Test-Households.ps1](../tools/Test-Households.ps1) and [Test-Frontage.ps1](../tools/Test-Frontage.ps1) with LLVM-MinGW and a separate fresh -OutDir for each. See the [project guide](../production/Revolutionary/README.md) for engine commands.

### What these checks cover

The project uses the existing rig with varied clothes, build and heading. The register painting is shared. A worker's production begins on assignment. The walk is saved, and arrival ends at a work position. Individual job animations and complete workday schedules remain open. One valid home near the depot used to put its fourth resident inside that building. The regression checks all four spots at all 36 keyboard sites and verifies the replacement position. The save validator checks path segments against permanent obstacles. It cannot infer when every later building was erected from an older path.

The four capture pages use the game's input dispatcher, a projected house ray and scripted checkpoints. The packaged restart tests use isolated slots. They do not establish open-world or full campaign performance. The approach camera keeps the bridge visible. The withdrawal view can still put people behind the panels. The wide completion shot crops one person at the foot of the frame. The close view shows all four. The crew’s cart grip and on-site task motion need work. Only the small crossing is present. The Spawn project, the Godot reference and public releases were unchanged.


## Unreal 0.11 · A House on the Brook

In command view, press **4** to survey a home. A rejected position or a cancelled preview costs nothing. A confirmed home costs 30 timber, 15 funds and two available hands. The cart leaves the depot and unloads at 30 seconds of work. A foundation and then a timber frame occupy the same site. A finished home releases both builders and adds four workers. **M** sends the company to the far-bank camp for supplies.

### Checks run on this PC

| Check | Observed result |
|---|---|
| Portable C++17 | 32 programs passed. House input passed 50,291 checks, the cast test followed 2,400 ticks and the camp order passed 808 checks. |
| Saves | 141 schema checks passed using native inspection, including live village 6, ALDER1 and ALDER2 saves. The homestead fixture run included 4,977 checks. |
| Site sweep | 160,964 assertions and 50,689 save round trips passed. Both openings had 36 legal first positions, 706 ordered pairs and 3,420 ordered triples. All 42 near-capacity sequences passed. |
| Supplied campaign | 372 sample chapters completed after a physical camp visit. Immediate rally lost 216 of those comparisons. One three-home example began with 418 village food, 17 carried and 12 in camp. A 20-second trip raised carried food to 27. The comparison changed from 25 progress to 84. |
| Blender and imports | Two editable Blender files cover the construction stages and the cart assembly. Unreal 5.9 reloaded both building stages, the bed, the wheel and the load in fresh processes. One assembled cart uses 9,440 triangles, including two instances of the wheel mesh. |
| Unreal 5.9 | Data validation, all seven automation tests, Windows Development packaging, the complete 44-file archive check and 28 release-tool tests passed. |
| Packaged saves | Six isolated launches exercised the chapter, skeletal cast, workforce and separate construction save and restore processes. The construction save was at tick 467 of 1,200. The restored crew finished with 76 available workers and seven buildings. A separate run restored both disposable 0.10.1 workforce generations and preserved their hashes. |
| Compatibility | Unreal 5.8 compiled the editor in an isolated copy. All 66 module source files matched the production input. Only 5.9 was packaged and tested at runtime. |
| Rendering | Sixteen native 3840 × 2160 views and twelve 2560 × 1440 views. Each run verifies its image dimensions and gameplay markers. The Site views use checkpoints. House and Stand follow live time. See the performance report for measured intervals. |

The final input manifest contains 248 files, including 45 imported Unreal assets. Its SHA-256 is 5c6ea95dee411b79a0f8fe1a4d9e31b6453e5462c25ccaee188bf761c816ae48. The verified 47-entry Windows ZIP SHA-256 is 968c16ef67f57a0ea4a85d42d5bbeb48a9cb95732929d1344d39c6685a4e9d2d. The private editor ZIP contains the project, matching source and Content files, the input manifest and the play guide. Source control excludes the imported assets, local saves and binaries.

### Limits

The offline guide contains the original sixteen 4K PNGs, verified by hash. Its desktop and 390-pixel layouts were checked in a separate browser profile. The real-renderer checks use the game’s input dispatcher with scripted actions and camera positions. They do not establish a human playthrough or physical mouse accuracy. The new home survey uses a level plane and one-metre increments. Reservations and fixed approaches limit the current positions. Buildings appear in discrete stages. The two builders travel beside the handcart with ordinary locomotion. Hand contact, individual construction actions, free rotation, flexible farms and general cart collision are unfinished. The four arrivals count as residents in the labor register. Their personal household stories and door-to-work journeys are future work. The raised camera shows both builders during the delivery and the full roof in the completed-house view. The lower message strip can still hide a builder’s feet. The right command panel can cover part of the column approaching the crossing. Pan the camera or use F10 for a clear view.

The crossing remains a small staged encounter. The benchmark cannot establish a stable frame budget throughout an open world or the intended scale of 5,000 people. The Godot prototype was unchanged. No Spawn deployment or public release was made for this milestone.

## Unreal 0.10.1 · A clearer crossing

The revised HUD leaves the left and center open to world input during the live defense and combines the watch along the bottom. In the 1600 × 900 layout, the overhead center is clear from y 199 to 725 up to x 1243. The first-person center is clear across the width from y 94 to 725. Occupied and ordinary village layouts retain their existing controls. The injury text separates Daniel’s earlier loyalty loss from the free replacement. The care offer now shows village food.

All 28 portable programs and all six 5.9 automation tests passed. The package passed data validation, cooking and file verification. All 224 inputs matched the live files and the build snapshot. Changes from 0.10 cover four interface files, two tests and the project version. The SHA-256 of the input manifest is fc4bc7b743f7edfdfc34797ff3db6abe1d4528045d19462513e2f5a284406d5f. We verified all 47 Windows ZIP entries. The Windows ZIP SHA-256 is 241f5381ff19198d7ccb96a66e0db8890b03f2ef2996fb2f4b220996f782b9b8.

Four packaged launches checked the chapter, cast and workforce save and restore. We recorded six D3D12 runs covering 24 [timing windows](PERFORMANCE.md) at two resolutions and repeated four windows after a severe slowdown. The crossing tests kept the same simulation across overhead and officer view, held the crossing and completed Jonas’s shift. Care images show the recovery offer before treatment. Comparisons use independent scripted runs. Position and timing can differ. A separate 5.8 editor compiled from 61 matching source files. The new 5.9 player also loaded a disposable copy of both 0.10 workforce saves without changing either file. Runtime results cover only 5.9.

**Important performance limit.** With the same executable and settings at 1440p, the four workforce views averaged 2.88–3.29 FPS in one process and 96.02–142.95 FPS on the repeat. We kept both runs. Neither adapter occupancy nor memory totals identify the cause. Stable 60 FPS remains unverified.

## Unreal 0.10 · Who comes home?

**Verified Windows build.** The 5.9 editor compiled. Data validation, all six Unreal automation tests, cooking, packaging, launch checks and file verification passed. We compared all 224 input hashes with the game and its isolated project. The input manifest SHA-256 is 36c9be3578ffd1984beec272194bbf6093123c9757846150afd73bddefbed49c. The editable project includes 40 imported Unreal assets and omits the test injected during packaging. An isolated 5.8 editor compiled with the same 61 C++ project source files. Runtime testing covers 5.9.

An earlier editor validation failed when the local Zen service shut down during startup. The 5.9 release script now supports an optional second writable file cache. A fresh build used both stores on the build drive. See the [release instructions](../production/Revolutionary/README.md).

We checked the 44 original game files and compared each of the 47 Windows ZIP entries with its source, including the [player guide](../production/Revolutionary/PLAY-WINDOWS.md) and both launchers. The Development ZIP contains 395,467,648 bytes and its SHA-256 is 998fe44032dc6abc486850dbf5642db56ccb80f5e77ffe29f1b9ab039a5c83a1. The game, editor, captures and editable art are local handoffs. The repository carries source and reproduction instructions.

**The household.** BrookWatch joined VillageRoundTrip, IndependentGeneral, ReturnFare, Workforce and SawyerHousehold. It uses temporary Unreal slots for shelter and injury, including relief, retreat, return and care. In the shelter sequence Jonas leaves plot 1 and Amos Winthrop takes place 3. Jonas returns after victory. On the other path his leg injury removes him from production and the family can spend four food after retaking the crossing. The final care capture shows that offer. In the ordinary chapter Daniel can only receive a commission after the first crossing.

**A one-second difference.** The [standalone scenario check](../tools/CrossingScenarios.cpp) ran 169 complete defenses with exact save round trips. One additional farm, a local recruit, the first four petition choices on option 1, a completed wagon hold and a late shift give these outcomes. B starts the timer and the C order is issued after the indicated number of simulation seconds.

| Time before order | Progress at 25 seconds | Final result |
| --- | --- | --- |
| 13 seconds | 26 | Held, Jonas finished his shift |
| 14 seconds | 22 | Held, Jonas hurt |
| 25 seconds | 0 | Held at 64 |
| 26 seconds | 0 | Lost at 59 |

Nathaniel’s three control modes gave the same outcomes because Isaac was also present. A later run compared Daniel’s commission with a common meal, using the same repair, camp visit and return. An order at 24 seconds ended at 69 with the independent group and 55 without it. The letter alone did not change tested outcomes. The guard reacts to danger on its own.

**Continuity.** Four packaged launches passed the chapter, cast, workforce save and restore checks. We restored copies of two test slots from each of 0.9, 0.8 and 0.7 and verified the original and copied bytes. The village record supports version 5 for shift and withdrawal state. ALDER1 and ALDER2 journals remain readable. The standalone inspector passed 96 checks and both committed fixtures. The repeated-defense checks include an injury that predates a second encounter.

**Other checks.** All 28 portable C++ programs passed, including 21,622 relief checks, 19,038 interface checks, 273,612 encounter checks and 18,480 draft poses. We verified the 18 opponents walking, waiting and turning. Campaign data passed 384 budget checks and 20 invalid changes. All 28 offline release tests passed with the art kit enabled. The revised pasture material widens the turn. The horses and harness use procedural motion with curved reins. The seated driver is a static Blender asset. The separate [construction study](../art/construction/README.md) has no effect on this game.

**Rendering.** The [measured results](PERFORMANCE.md) cover 18 packaged D3D12 runs, 72 timing windows and 36 distinct 4K images. The live crossing windows averaged 128.8 FPS at 2160p and 247.1 FPS at 1440p. The benchmark is scripted and uses offscreen rendering. Input latency and sustained interactive 60 FPS remain unverified. At the crossing, command panels obscure parts of both groups. A dispatch can still say the column is approaching after the objective changes. The [image review](NEON_REPORT.md) also flags the care offer and the cost of calling Amos.

One fixed-plot village, a scripted chapter and a small encounter are playable. Individual combat, free construction, active family succession, a complete continuous historical world and large battles remain in development.

## Unreal 0.9 · The Return Fare

**Windows build.** The Unreal 5.9 Development package passed project and kit checks, data validation, all five Unreal tests, cook, staging and receipt verification. IndependentGeneral, ReturnFare, SawyerHousehold, Workforce and VillageRoundTrip all passed. An earlier candidate failed during the handoff between the Zen cook store and UnrealPak. The release command now cooks to files in the isolated build directory and keeps the final IoStore containers. A new build completed from the start. The SHA-256 of the 217-file input manifest is 90e67e68d0592af180799601785aa4c113ae6346de62cd100afb6faa3fae73b0. We compared all input hashes with the project and the build copy. An isolated Unreal 5.8 editor module compiled from matching C++ sources. Runtime verification covers 5.9 only.

The local Windows ZIP has 44 original archive files, a short player guide and two fixed-resolution launchers. We read all 47 entries back against SHA-256. The ZIP digest is 2e5e82e36d2cc51141604e15552b1fc387b32778ec8539779b65420381c5cdf5. The separate editable project includes the 40 imported Unreal assets. The Git repository contains their pipelines. Keep imported assets and generated engine files out of source control.

**Two decisions, two routes.** The scripts ran through the live chapter interface. For cash, Jonas Fiske remained at his farm and added 0.05 food per simulation second after delivery. For feed, we assigned him to the timber yard where he added 0.04 timber per second. In both runs Daniel Sawyer took six volunteers. He agreed on the cash path, travelled to the 38 m crossing and had five of the original 25 seconds left at the observation point. He declined on the feed path and patrolled independently. The paired scenarios also differ in employment. Separate domain tests isolate trust, staffing, arrival, supply and succession. The letter can be answered once and reopening a save cannot repeat the fare or the request.

**People and travel.** The [driver](../production/Revolutionary/ArtPipeline/Teamster/README.md) has 10,380 triangles and 5,384 vertices. The new color channels preserve the original UV layout. We checked exported geometry, Unreal receipts and the driver, unloading, turn and home views in the cooked game. The [woodland](../production/Revolutionary/ArtPipeline/Woodland/README.md) has 532 trees, 553 shrubs, 31,578 grass clumps, 1,182 reeds and 234 stones. The art archive passed both checkers on a fresh extraction, with digest a90f9e655cf7ee57c2917a930dbae9bb65faa006260f64612ab6195664d3a8ee. The seated driver is static relative to the wagon. Horse and harness motion is procedural. The cart test limited yaw change to 3.5 degrees per simulation tick. The stride test covered 3,358 planted intervals. These are geometry checks. The reins still show an angular bend over the far horse and the team reaches the grass at the turn. The two groups can be hard to distinguish when they share the bridge.

**Save continuity.** The packaged bootstrap passed chapter and cast smoke tests. Separate processes saved and restored both workforce generations with a changed job, recruit, loaded cart and order in transit. We restored temporary copies of both 0.8 and both 0.7 workforce slots. Their original and copy hashes stayed unchanged. The fare uses the existing petition history. These tests use disposable profiles and scripted input. They do not exercise physical input devices.

**Offline verification.** All 24 portable C++ programs passed. They include 7,593 household checks, 15,499 family book checks, 57,841 village checks, 634,130 stress ticks, wagon motion and independent patrol clearance. Both save fixtures, 384 opening budgets, 20 invalid campaign changes and 27 release tests passed with the kit enabled. The release inventory includes the save fixtures and rejects empty or unresolved JPEG assets. Full kit packaging requires both driver assets and four illustrated chapter inputs.

**Visual and timing checks.** Twelve Windows D3D12 runs covered 24 scenes at each resolution. All logged the driver, all campaign illustrations, seven woodland species, 34,079 placements and three surface materials. The [performance report](PERFORMANCE.md) separates the eight main camera views from the sixteen posed or paused scenes at each resolution. The additional 1440p watch averaged 17.1 FPS under heavy adapter load, and the held return view had a 528 ms interval. A short village test cannot validate sustained 60 FPS or a large battle.

The current chapter covers a village and crossing with a timed defense, one authored household and a small independent patrol. Up to two active independent groups can appear with at most twelve visible people each. Founder succession, the campaign clock in live saves, larger encounters and a traversable thirteen-colony landscape remain future work.

## Unreal 0.8 · Woodland and crossing

**Windows Development build.** The 5.9.0 build passed project and kit checks, all four Unreal automation tests, cook, staging and receipt validation. The tests cover the story, independent commands, workforce continuity and village round trips. A separate copy compiled the 5.8 editor module. Only 5.9 ran the packaged game. The 47 files in the local ZIP include all 44 archive files, the guide and both launchers. The verifier read back each file and compared its SHA-256. The ZIP hash is `e216188cb5539cc7176620a4b8df2663ad281bb5d1fa46b76cadef8e429fbe1a`.

**A worker and a wagon.** The packaged bootstrap passed chapter and cast smoke tests. Two more processes saved and restored the starting village and a second generation with Jonas Fiske in the timber yard, a local recruit, a loaded wagon in motion and an order in transit. The restore verified state against a replay and advanced to the crossing. A separate restore used temporary copies of both 0.7 test slots. All four original and copied file hashes stayed unchanged. These tests use isolated profiles and scripted commands. They leave player saves alone and do not test physical keyboard or mouse input.

**Scene.** The [woodland kit](../production/Revolutionary/ArtPipeline/Woodland/README.md) adds seven Blender models to the existing kit. The final FBX round trip and Unreal receipts checked mesh identity, bounds, materials and scale. The earlier checker suite passed 55 cases with valid and corrupted inputs. The local art ZIP includes the edited Blender scene, FBX files, receipts and scripts. Its SHA-256 is `f64291eaa1a94ce698ac4aad98d329a3c80ee6027052f46a0ab7ddf6b9ed3f2b`. Each packaged render run logged three surface materials and 34,118 instances across 532 trees, 629 shrubs, 31,530 grass clumps, 1,182 reeds and 245 stones. A deterministic layout leaves plots, roads and the crossing open. Bridge detailing adds braces, fasteners and wear marks. Trees use one authored level of detail. Scenery has no gameplay collision or navigation effect.

**Measured behavior.** Eight cameras ran at both 3840 × 2160 and 2560 × 1440 in the packaged D3D12 game. Both workforce runs required the selected worker's marker at capture time. We inspected the eight native 4K images and compared them with 0.7. The 4K overview hit a severe slowdown on a second run. See the [original and repeated frame timings](PERFORMANCE.md) for the conditions and limits. All eight 1440p views met the 16.67 ms target at the 99th percentile in the short initial test. Sustained play remains unmeasured.

**Other checks.** All 20 portable C++17 programs passed. These include 323 field watch checks, 15,358 Work Book checks, deterministic woodland placement and 17,680 workforce stress states. The Python release suite passed 26 tests. The [play guide](../production/Revolutionary/PLAY-WINDOWS.md) and [build guide](../production/Revolutionary/README.md) cover use and reproduction.

**Limits.** This is a development chapter with fixed plots, a single village and a timed defense and return. The player can switch to an officer. The opposing group is a visual representation of encounter pressure. The wagon has no visible driver, the team has stylized movement and a roof can conceal a worker. Full encounters, a live family campaign and a traversable colonial world remain ahead.

## Unreal 0.7 · The Return Fare

The Windows Development ZIP contains 47 files, including a launch guide and optional 4K and 1440p launchers. SHA-256 is `e8dd5cbd08f8cd0649ea0683da178a640b367c0cd4c69942b58c7d5b258450b8`. All original archive files matched the final folder. Every compressed entry was read back and compared by SHA-256. The local game and ZIP are development copies.

**Build.** Unreal 5.9.0 validated the project and 13 imported kit assets. Four automation tests passed for independent command, the story, workforce continuity and village round trips. A prior cook failed when the local Zen service returned HTTP 507. A clean run used a different local drive for the build and a process-specific Zen cache. It passed cook, archive inventory and receipt verification. No permanent engine settings changed. A separate copy of the 0.7 editor target also compiled under UE 5.8. Only UE 5.9 ran the package and rendering checks.

**Runtime.** Four separate launches through the packaged Windows bootstrap passed with a temporary profile and rendering disabled. The chapter and cast tests ran first. The third run saved a starting chapter, then a changed chapter with Jonas Fiske assigned to the timber yard, a local recruit, a moving loaded wagon and a pending order. The fourth restored both generations, compared the full state with an independent replay and proceeded to the lieutenant at the crossing. These tests issue desk commands in code. They do not exercise physical keyboard input.

**Rendering.** The packaged D3D12 test recorded the Work Book, staffed yard, moving team and officer at 3840 × 2160 and 2560 × 1440. Each camera has at least five measured seconds after warm-up. See [timings and scope](PERFORMANCE.md) and [reproduction steps](../production/Revolutionary/README.md).

**Portable checks.** All 18 C++17 programs passed, including 238 workforce assertions, 17,680 stress states, 15,340 Work Book checks and 124 work paths over 521 frames each. The compatibility suite reached 288 checks with pre-change fixtures. The standalone inspector accepted six expected records and rejected the deliberately damaged recovery record. Separately, 26 packaging tests and 80 preview save checks passed. Godot and the preview retain their own save locations.

**Limits.** One village, fixed building sites and an economy-driven, timed defense. The camera can enter the officer's view. Detailed enemy encounters, a persistent founding family in the live campaign and intercolonial travel remain future work.

## Version 0.6 · The village at work

The Godot reference is commit 096aca6. The Windows ZIP has SHA-256 `33c32e45fa3ba2589ce65f9caa27ebaa2acc14b5e76dc31f14a8293e5c00f78a`. Its embedded executable has SHA-256 `f845760213fc4aeec04f78a80e2a6f23d113e61058c952bc6c4300e34bf01090`. The archive passed CRC and all seven entries matched the source files byte-for-byte.

All 15 Godot suites plus the headless scene smoke passed on the Blender village and from a fresh index checkout with fallback buildings. Run `tools/test.ps1 -Godot <Godot-console-executable>`. Worker tests cover live posts, two staffing dead ends, housing, transfer conservation and save/restore. The company suite reproduces a post-defense roster rebuild and downed characters after reload. Wagon checks measured a maximum 0.515 metre team displacement per 100 ms in the sampled turns. Site checks cover existing fields, delivery lanes, turning bays and worker paths. The repair suite pays each of the four choices, reloads it, reopens its illustration, checks physical details and verifies a second inspection spends nothing.

Twelve actual release runs used a real RTX 5090 renderer and temporary saves. The capture modes were workbook, bridge, workers, company06, mend_roofs_first, salvage_crew, fresh_boards, reopen_the_span, worksite, story, officer and defense. All twelve returned a successful capture result and scene check. Use `Revolutionary.exe -- --smoke-test --capture-mode=bridge --capture=C:/scratch/bridge.png --save-path=C:/scratch/check.json` with an existing scratch folder. The [performance report](PERFORMANCE.md) covers an instrumented candidate before final adjustments.

The native campaign is based on commit 9e2401c. Return-Fare-0.6-Windows.zip has SHA-256 `b6ccd1d032d18aa114adf89e029708a1e514913b07d8d55abd5f9f5e0dfb0e33`. Its standalone C++ OpenGL preview passed the recovery check with 16 rendered buffers and a CPU check after extraction. The latest portable suite contains 12 programs, including 601 clock checks and 189 family checks. The latter two cover domain candidates only. Existing campaign saves retain their legacy meaning.

## Unreal 5.9 · Windows package

Unreal 5.9.0 built the Win64 editor and Development game using MSVC 14.44, Windows SDK 10.0.26100 and .NET Framework SDK 4.8. The final scenery and camera changes also compiled in an isolated 5.8.4 editor build. The packaged game and all current render checks use 5.9.

The editor imported thirteen Blender meshes, the animated character kit and a new instanced landscape material. Unreal automation passed IndependentGeneral, ReturnFare and VillageRoundTrip. The package workflow verifies original source hashes and all 44 files supplied by the build before adding the play guide and optional preset. All 26 Python release tests passed including the kit receipt fixture. A fresh isolated launcher run emitted REVOLUTIONARY_SMOKE_PASS and REVOLUTIONARY_CAST_PASS. The initial stage contained 24 members. [Measured performance](PERFORMANCE.md) records both resolutions, including an earlier severe hitch.

Render log notes include a missing default spawn class and an unavailable CSV profiler tool registration. The controller creates a separate runtime camera, and the benchmark records its own frame intervals. Neither warning prevented launch, the chapter tests or screenshots. Check both again before a public build.

The archive is for local Windows development. The ZIP and extracted files were verified by content hash. Keep existing Godot and OpenGL saves separate. The new camera angles, instanced scenery and rendering checks do not add a continuous world or individual large-scale battle simulation.

- ZIP SHA-256 `dd93bade40a8eaa484b5f893ef6eda637396f1b25de7767e121f131785f5ed31`
- Build receipt SHA-256 `27581d3e8f527a86e064eb6383355dc31f5adb7c0a46d0f1833c449145c14a5f`

## Version 0.5.1 · Ridge camp interface

Windows archive SHA-256 `d779a7b146b2c0d5049a8465106be4a727359a439887bc80c1d6071eeb0ce553`. The three release checks show the journal cover, ledger and actual camp HUD. The occupied view marks village reserves as inaccessible and the wagon as stranded. The journal leads directly to the next choice and uses the same resource name as the header. The 0.5 save slot is unchanged. The same seven Godot suites passed with models and again using fallback buildings.

## Version 0.5 · After the Crossing

Windows ZIP SHA-256 `e25ee7aaf7a4fe2c6b16e7e8a0f976b8aae0984bef7fae39383aaa53347976c2`. Four graphics checks of the packaged build passed, covering the ridge, ledger, camp and chapter. The coordinator checked the compressed archive and matched each extracted file byte for byte. The Godot suites passed 115 campaign, 29 integration, 228 opening chapter, 110 scene with generated art, 218 recovery and 84 recovery scene assertions. The separate battle suite passed.

The recovery checks exercise an empty camp, absent speakers, reserved labor, a mid-shift save, a paused repair and a mid-recapture save. They check that missing food can leave an obligation unmet, the wagon remains separate, and a recapture transfers the remaining goods only once. The 12-second return is a timed control objective. Full loss of the company still needs a reload. The 0.4 performance report covers the earlier village and crossing workload only.

## Version 0.4 · The Return Fare

Windows ZIP SHA-256 `6B105857BF022789C5B854F93820934AC9FC31DFE0729EC82CAD902DB7CDE5F2`. The packaged files were checked against their originals. Eight release runs on the development RTX 5090 exercised the game and captured the menu, village, company, journal and crossing. They establish visual and functional coverage only.

The 0.4 story suite passed 175 assertions. Tests include a delayed wagon and reload, an independent reply, keeping the company, withdrawal and loss. The release includes six decisions and 24 founding profiles. Losing or leaving the crossing concludes this version of the chapter. The river is scenic. Independent armies are represented by reports.

Use the repository test script for an asset import, campaign, battle, integration, story, scene and smoke checks. Blender sources and export validation are in [the art kit](../art/README.md).

Validated on the development Windows PC with Godot 4.7.2. See `PERFORMANCE.md` for hardware, scenarios, limitations and measured timings.

## Version 0.3 village art

Eleven original Alder Brook meshes were converted from Blender exports and bound to shared mipmapped materials. The data suites passed 115 campaign and 29 integration assertions, as well as the battle suite and smoke scenario. The scene passed 66 assertions with the art kit and 52 using the procedural fallback. Six release runs on the RTX 5090 captured the village, house, farm, smithy, wagon and normal gameplay. The package was checked against the uncompressed files. Version 0.3 still uses the schema 2 save slot. Scenery and character art remain incomplete. These captures do not establish representative frame rates.

## Version 0.2 automated checks

- Campaign: 115 assertions covering production, workforce, construction, recruitment, supplies, route disruption, the 100-person cap, distinct identities, council effects, independent commissions, funding, autonomous recruitment and atomic save validation.
- Battle: ammunition and reload, casualties, controlled officers, movement, deterministic JSON continuation, malformed snapshot rejection and separation of 15,000 opposing troops.
- Economy/battle integration: 29 assertions covering recruitment, interrupted deliveries, army-to-soldier cartridge transfers, fired ammunition, casualties, wounds and a combined save.
- Main scene: 50 assertions covering repeated roster rebuilds, fractional ammunition conservation, post-casualty recruitment, officer appointments, independent commissions, member identity mapping, real save/load, pending orders and inconsistent identity/team rejection.
- Scene smoke: creates a village, advances production, begins a defense, dispatches an order, enters and leaves officer view, saves, changes live state and verifies that reload restores it.

All suites passed for version 0.2.0.0, including two headless scene smokes covering commissioning and reload. The exported Windows executable passed four separate renderer runs, including an independent commission/save/load scenario. Its smoke checks are explicit runtime conditions, so they remain active when release builds strip GDScript assertions. The packaged Windows ZIP passed its CRC integrity check. Save schema 2 intentionally rejects earlier prototype saves.

## Visual verification

Captured and inspected the actual exported Windows executable's village/command interface, officer view, Company & council panel and seven-start selection menu using the RTX 5090 renderer. The company capture shows a commission reducing the personal band from 24 to 17 while Isaac Ward leads seven people independently. Corrected overexposed terrain lighting, road winding, officer spawn positions and control-panel visibility in first person.

## Limits

This validates an early playable prototype, not a finished campaign or AAA release. Independent armies currently exist as campaign records and reports, without visible world armies. Tests do not establish historical fidelity, full-world streaming, sophisticated formation tactics, realistic ballistics, finished art, production AI, occupation recovery, or finished-game performance at the 5,000-total battle target. The archived 15,000-soldier stress test is outside current product scope.
