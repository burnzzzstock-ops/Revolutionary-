# Revolutionary · The Return Fare

**First mission · Campaign content 1.0.0**  
**Setting** · Alder Brook, a fictional Massachusetts village west of Boston, May 1775. This is the content specification. See the [preview guide](../Preview/README.md) for the implemented controls and scope.

> “Do the horses eat on the way home? Then count it.”  
> Daniel Sawyer, teamster

Nathaniel Mercer promised a teamster full pay to bring an empty wagon home. His father Elias finds the signature in the public book. By the time the wagon reaches the bridge, two families are waiting for a ride and the hire covers freight alone.

A single road links the mill, the depot, the crossing and the company store. The player can follow people and goods along it. The same route has to feed the company, make room for households and reopen after a British attempt to cut it.

[Meet the company](Company.md) · [Read the six decisions](Decisions.md) · [Check the seven regions and sources](Regions-and-sources.md)

## Play through the opening on paper

| Stage | Player decision | What changes on screen |
| --- | --- | --- |
| 1 · The mill key | Staff both farms and the depot. Spend 35 timber and 20 funds on a third farm, then settle the flour petition. | Three additional workers report to the farm. Show production less upkeep over a tick, with wagon movements listed separately. Seal the names and Joseph Carter’s loyalty rises from 55 to 61. |
| 2 · A day away from work | Settle the unpaid wages. Recruit a local or an outsider. Confirm both officers or appoint a replacement. | The 24-person company grows to 25. A local reduces available civilians from 72 to 71. An outsider leaves 72 but costs 10 more funds. Show 19 staffed jobs in either case. |
| 3 · The return slip | Set a reserve, honor or renegotiate Nathaniel’s promise and release the first load. | Physical cargo leaves village stock on loading. The company receives it only on arrival. Watch the same wagon turn home. |
| 4 · Room on the road | Pay 12 village funds for a hired cart or issue 10 food from company stores to the walkers. | The cart holds the returning wagon for 12 simulation seconds. The walkers leave the road clear. Show the families arriving before the alarm. |
| 5 · Alder Brook Bridge | Remain in overhead command or enter the current lieutenant’s or sergeant’s view. Hold the crossing or withdraw. | A single encounter records who came back, actual injuries, supply use and control of each site. Pause freezes timers. Changing view preserves orders, progress and delayed delivery. |
| 6 · A board turned over | If both sites are friendly, compare Warren’s new timber with Hayes’s paid sorting crew. | Pay 32 timber and 8 funds, or 12 timber and 22 funds. Either inspection reopens the road. Hiring Hayes brings his loyalty from 55 to 61 if he is present. |
| 7 · Letters home | Commission a trusted leader and six volunteers or pay for a shared meal and keep the company together. | Preview exact people, vacancies and cost. An independent general can decline a letter. Show remaining civilian capacity, households’ support, wounded people and each store before saving. |

The planned battlefield remains on the village road. Seven proposed starting regions share one continuous thirteen-colony world. The personal band caps at **100 distinct people**. The future major battle target is **5,000 combatants across all sides combined**. The starting roster, event layer and map proposals here establish no performance or engine result.

## If the crossing falls

| Final control | End of this encounter | Condition for repairs |
| --- | --- | --- |
| Village and bridge held | Close the span for inspection. Keep cargo and position intact. | Offer the two funded bids immediately. |
| Village held, bridge lost | Save a fallback at the village. Keep the wagon where it stopped. Show the unpaid bills and the food still at home. | Resume the repair stage only if a later world event restores friendly control. |
| Village occupied | Save a camp ending with the people and goods that actually escaped. Seal the occupied inventory and keep the wagon separate. | Both sites must return to friendly hands. Retain damage and the original ledger. |

Occupation takes precedence if both sites fall. The later recapture campaign remains outside this first mission. Neither fallback grants free supplies or silently restores the road.

## Rules for integration

- **Identity** · The twelve profiles enrich the first twelve of 24 existing locals. Join on `patriot_00001` through `patriot_00012`. Elias is `founder` at headquarters outside the band. Nathaniel and Isaac start in the two field offices. Current saves own health, loyalty, status, rank and service history. A new appointment vacates the previous occupant’s office and cannot give one person both roles. Require a living, active, appointed lieutenant or sergeant under personal command for first person.
- **Labor** · Available civilians equal resident population less living mobilized locals, including those serving independent forces. A local reduces capacity even with idle hands. Display actual vacancies separately. Both recruitment paths spend one arms unit, six ammunition and two food. Issue the arms to the recruit and move food and ammunition to company stores. Charge two funds locally or twelve outside. At the cap, credit the existing muster without another charge. Show a shortage before committing.
- **Wagon** · Use `village_army`, one staffed depot, a 22-second leg and separate village, cargo and army ledgers. Enable automatic service after the return-fare decision. Load each good up to the smallest of capacity, unmet demand and surplus above reserve, floored at zero. The JSON gives the targets and three reserve settings. A blocked wagon retains cargo, direction and progress. An expired cart hold never overrides hostile control. Check for demand and surplus before the first trip.
- **Council** · The six proposals are one-time scenes. The prototype’s repeatable policies remain separate. Show the cost, store, support and named reactions before acceptance. Validate location, eligibility, affordability and unresolved event ID together. Debit once and record the chosen ID, clamped reactions and consequence atomically. A failed choice leaves all state unchanged. An absent speaker yields the situation text alone. Keep written bids valid through the crews. Skip reactions for absent or fallen people.
- **Commission** · Before any reaction, require a living active leader with at least 60 loyalty and six other distinct living active volunteers. Preview the group, preserving the other officer when possible. Charge the village **once** for 57 funds, 28 food and 42 ammunition. The funds cover organization. The food and ammunition become the new force’s stock. The event cost and commission rule describe that same debit. Apply reactions to those present, transfer all seven existing identities with wounds and history, cancel their personal orders and vacate their posts. They leave the band and keep their mobilization status. If one leaves officer view, return to overhead.
- **Independent command** · The force chooses its own objectives. The founder may toggle treasury support and send a request. At a funded 60-second recruitment check, a new outside recruit costs the same real village resources as above and joins that force alone. Require available funding and an unoccupied village. Reports occur every 90 seconds. Evaluate the letter when the force receives it. Short food takes priority, then an existing road commitment, then other plans. No reply issues an order or guarantees aid. No recall is proposed for this slice.
- **Save boundary** · Persist every field listed in `rules.settlement.save_fields`, including the wagon’s direction, cargo and remaining hold, identities, offices, force resources, resolved IDs, delayed orders and camp manifest. Never reapply the opening data to a running campaign. Test saves with a wagon in transit, during the hold, after a withdrawal and immediately after the seven leave.

## Run the checks

From this folder with Python 3.10 or later, using only the standard library, run

```powershell
python -B validate.py
python -B validate.py --demo AAAABA
python -B validate.py --demo BBBBAB --source outside --priority reserve
```

Each letter selects A or B in [scene order](Decisions.md). The rehearsal isolates purchases and transfers. It uses one farm purchase, one recruit, one round trip, a held bridge, an illustrative wound for Ward and no other losses, production, upkeep or battle expenditure.

| Example | Village food / timber / funds | Army food | Support | Personal / independent | Available civilians |
| --- | --- | --- | --- | --- | --- |
| AAAABA · local · balanced | 134 / 133 / 113 | 50 | 79 | 18 / 7 | 71 |
| BBBBAB · outside · reserve | 126 / 113 / 205 | 40 | 69 | 25 / 0 | 72 |

The first example transfers Ward and IDs 3–8. His health stays at the illustrative 74. The independent store starts with 28 food and 42 ammunition. All three reserve settings permit a full first load at these opening balances. Their differences matter as stocks drop.

[Campaign JSON](campaign.json) · [JSON Schema 2020-12](campaign.schema.json) · [Offline validator](validate.py)

The validator covers the bundled schema keywords, linked IDs, payments, control rules, negative cases and 384 opening budgets. For a separate full schema check in PowerShell 7.7, run `Test-Json -LiteralPath .\campaign.json -SchemaFile .\campaign.schema.json`. This content version is independent of the prototype’s save format. Engine import, combat outcomes, live timings, persistence and balance still require integration testing.

## The front step

`doorstep.jpg` is the shared illustration for the residents book. The four adults moving into a newly built home are fictional, and the scene represents arrival across households. Individual names, assignments and service records come from the simulation. The 3D cast uses separate game meshes.

One original 1344 × 756 JPEG from Nano Banana through Gemini Neon in Antigravity. The existing Alder Brook painting supplied the palette reference. No image edits. SHA-256 `e8eb4f9140ff51c46296b7ae24b79255973a210f0eae2e3975cceecbcf971103`.

## Work Book illustration · 0.13

[workday.jpg](workday.jpg) is an original illustration produced in a single request through the signed-in Neon client and its built-in Nano Banana generator. The existing front-step illustration supplied color guidance. The 1344 × 756 JPEG is unchanged. With ten or fewer sites, the book has room below the site list for a view of field workers in May. The settlement model supplies all names, travel times and production rates.

## A Call Home · 0.14

[Care at home](care.jpg) is the shared illustration for the family request. Gemini 4 Neon High used its built-in Nano Banana generator once with the existing workday painting for color guidance. The original 1344 × 756 JPEG shows a worker entering a Massachusetts household. The cast and arrangement are illustrative. The current household register supplies the actual identities, relationships, shift and decision.

## The Timber Yard · 0.15

[The timber yard](yard.jpg) is the Work Book illustration for a selected lumber plot when space is available. Gemini 4 Neon High used the built-in Nano Banana image tool once with workday.jpg as the brushwork and palette reference. The original 1344 × 756 JPEG is unchanged. The shed, residents and timber seen in the world use separate 3D assets.
