# Neon work report · Revolutionary 0.20

## A Cart for Two Towns

Neon reviewed a general simulation question from an empty folder. No private game files were included. It suggested changing demand mid-route, rotating saves while unloading and checking for starvation when two recipients compete.

[OrdersInterface](../production/Revolutionary/Tests/OrdersInterface.cpp) changes the next priority while Isaac Ward's provisions are on the road. It restores saves one tick apart on either side of settlement. [OrdersSeasons](../tools/OrdersSeasons.cpp) follows two real harvests across the New Year and reopens five saves. The carrier obeys an explicit priority with a local food threshold. Giving equal turns to every recipient would conflict with that decision.

The build uses the existing Blender assets and in-game portraits. No additional generated art was needed.

## The First Harvest

Gemini Neon reviewed a general game-testing question from an empty directory. It suggested checking for a last-minute labor swap, a reload while the grain cart is moving and rapid calendar turns while stock is committed. Only the general question was sent. The earlier automatic approval review blocked external review of proprietary source. Source and project images stayed outside the model request.

[HarvestInterface](../production/Revolutionary/Tests/HarvestInterface.cpp) runs these controls through the game dispatcher. Releasing everyone in June and immediately rehiring all three produces 24 instead of 36 food. The cart trial restores at 360 points and checks that exactly 12 food become available once. The [farm tests](../production/Revolutionary/Tests/SeasonFarm.cpp) cover assignment, hunger, reserved goods and failed actions. Staffing stays assigned across seasons until the player releases the crew. The cart remains on native time while a Council turn changes the month. The existing Blender kit supports this gameplay work.

## Mill Road

Automatic approval review declined an external source review because it would send game code to Gemini. No source was transferred through that request. Gemini Neon instead received a general testing question in an empty directory. Its three suggestions were to pause on arrival, cross a calendar boundary in officer view, and restore an earlier journey after trade.

[MillTimeline.cpp](../production/Revolutionary/Tests/MillTimeline.cpp) turns those ideas into a native test. The run passed 3,088 checks and ten disk reopens. It verified a pending shipment from a Council save, resumed an officer walk through a calendar change, rolled back the exchange and replayed it. A strategic month passed without producing extra goods in Mill Hollow. Existing Blender assets support the route. This milestone adds no generated concept images.


## The Sixth Wagon

The first multi-file review timed out. A focused Gemini 4 Neon High review of [WarSmoke.h](../production/Revolutionary/Source/Revolutionary/Private/Tests/WarSmoke.h) identified a missing branch. The automated journal test read both existing decisions and finished each campaign. It never asked the player to reload the earlier slot and send the deciding wagon again.

The extra native test loaded the earlier slot through the journal, reset the interface, pressed **7** and sent a shipment with **F**. The resulting state matched the newer slot. The earlier slot with a fresh dispatch, newer slot with a paid dispatch and uninterrupted play all ended in month 96 with Massachusetts control 64. The three serialized stories matched across all 6,750 bytes. A second test recruited outside the book, ran thirteen seconds of village activity and resumed the campaign in the middle of a month.

A separate read-only review of two final 3840 × 2160 frames identified three secure regions in one and four in the other. Massachusetts moved from 49 to 64 control. The town held 40 less food and 20 fewer funds in the winning branch. The reviewer correctly flagged that the verdict shows the remaining cargo and recent deliveries, which can both be zero. Those are not lifetime totals. Use the sixth-wagon view in the offline guide to see the outstanding consignment and compare the two saved decisions.

This pass used the earlier illustrations. No image generation was needed to bring the Council into the game.

## Faces in the Ranks

Gemini 4 Neon High reviewed four unaltered 4K frames from the packaged Unreal 5.9 game in two read-only sessions. In the enlistment and brook views it read Enoch Pike's name, company number 25, 75 civilian hands and the follow action. The register shows that he has left his shift. Only the gameplay checks establish the actual staffing change and camera handoff.

In the two farm close-ups the reviewer could distinguish Enoch's gray temples, tied hair and dark waistcoat from Reuben's younger profile and brown waistcoat. The common work clothes make that distinction less certain at overhead distance. Use the household name and follow control to track a specific worker. Neither review measured motion or game performance.

The project retained the eight earlier campaign illustrations. No new image generation was required in this pass. The [character kit](../art/characters/README.md) supplies editable Blender sources and rigged models. Further portrait work is deferred while the campaign, economy and travel are built.

## The Timber Yard

Gemini 4 Neon High used its built-in Nano Banana tool to make [one timber yard painting](../production/Revolutionary/Campaign/yard.jpg) from the palette and brushwork of the [earlier Work Book illustration](../production/Revolutionary/Campaign/workday.jpg). The game uses the unchanged 1344 × 756 JPEG, 1,003,256 bytes. The tool gave no separate image-model version. The illustration appears in the Work Book when a timber yard is selected and the layout has room. The [3D yard](../art/timberyards/README.md) was built separately in Blender.

Neon reviewed four 3840 × 2160 stills from the Windows package. It read **Q** and **E**, 14 available sites, 25 timber, 15 funds and the rounded 30 m, 34-second trip. In the survey view, the gold line crosses the standing formation. In the delivery close-up, one builder partially hides the near wheel while the cart obscures the other builder’s legs. The image alone cannot distinguish physical clipping from perspective. The [movement checks](VALIDATION.md) cover the tested paths and a separate overlap between two marching company members.

The Work Book review identified Enoch Pike, one of four jobs filled at plot 8, a contribution of 0.12 timber a second and the village total of 0.28. In the relief view, the reviewer recognized the stone feet, grain, rope and shavings. The shed interior still has flat lighting, the dirt edge is abrupt and the hands look stiff against the tools. Two people visibly share one face. Priorities are better ground blending, hand contact through a full shift and distinct faces that persist across shifts and service.

These still reviews cover legibility and composition. The [timings](PERFORMANCE.md) and separate-process load tests cover runtime behavior.

## A Call Home

Gemini 4 Neon High used its built-in Nano Banana tool once to produce the [care request illustration](../production/Revolutionary/Campaign/care.jpg). The reference was the earlier [Work Book painting](../production/Revolutionary/Campaign/workday.jpg). The project uses the original 1344 × 756 JPEG, 853,958 bytes, unchanged. The tool exposed no separate version for the image model. The painting appears in the household book. The worker portraits show live Blender geometry rendered by Unreal. All seven campaign images loaded in the Windows game.

Neon read the initial and final 4K request screens. It correctly identified Enoch Pike, Caleb Munroe and Reuben Fiske, both resource costs, the support difference and the outcome. Neither screen showed clipping. In a second review it could distinguish the slate and brown waistcoats but found the repeated face, angular hands and stiff grips conspicuous. Both close portraits crop out the tool head. They cannot establish contact with the soil. Varying the heads and refining the hands through a full work cycle are the next character priorities.

The reviews used four stills from the packaged game. [Replay and process tests](VALIDATION.md) cover continuity and saving. The [performance report](PERFORMANCE.md) covers frame intervals.

## A Day’s Work

Gemini 4 Neon High used its built-in Nano Banana generator once to create [the Work Book painting](../production/Revolutionary/Campaign/workday.jpg). The earlier [moving-day painting](../production/Revolutionary/Campaign/doorstep.jpg) guided the palette. The saved 1344 × 756 JPEG is unchanged. The tool did not expose a separate image model version. The Work Book shows this illustration when there are ten or fewer sites. The six campaign images loaded in Unreal. All live workers, tools and plants use separate geometry.

Neon reviewed the packaged 4K Work Book and farm. It read three farm assignments, two people present, Enoch Pike still 42 seconds away, 0.44 food from the plot, village production net of consumption at +0.872 food per second, and household use of 0.228. It flagged a possible overlap of boots and rake with the plants. In a separate geometry check, the rake head passed within 3.56 cm of a nominal root at the sampled station. Plant variation can close that gap. The smallest nominal shoe clearance across six stations was 23.65 cm, or 18.61 cm allowing for the full range of root positions. The test did not measure individual leaf surfaces. The closer view shows the hands and feet. Aligning the stroke down the furrow and refining the wrists remain useful improvements.

In the overhead approach, the reviewer read the new company marker and its count of 25. The right panel still covers part of a British soldier. The formation stays in frame during withdrawal. The badge clears in the close view and after the crossing. The objective deadline and the remaining encounter time need distinct captions. Still images cannot establish continuity or timing. See [the test report](VALIDATION.md) for those checks.

## 0.12 · The People Next Door

Gemini 4 Neon High used its built-in Nano Banana image generator once. The result is the [household front step](../production/Revolutionary/Campaign/doorstep.jpg), an unchanged 1344 × 756 JPEG. The earlier village painting supplied palette guidance. The engine loaded the five runtime images. The household register uses the new one as a shared moving-day scene. The walking characters remain separate 3D rigs.

Neon reviewed the original 4K register and enlistment captures from the packaged build. It read Enoch Pike, 43, a carter in a household of four, the full first farm and Jonas Fiske's proposed displacement. It then read three civilians, company membership 25 of 100, 55 loyalty and 100 health. The household consumption figures were 0.012 and 0.009 food per second. No labels appeared clipped in those two views. The food rate lacks a consumption label, and repeating the household name costs useful space. Use a clearer consumption label on the next interface pass. The renderer and restart tests establish identity across the change.

Neon reviewed the packaged 4K approach and lieutenant view separately. It read 20 of 60 with 29 seconds remaining in the overhead shot and 74 of 60 with 16 seconds remaining beside Nathaniel Mercer's name. The right panel borders the final redcoat on approach. The identity of the controlled group was an inference in that view. Add a distinct selected-company indicator while keeping the bridge visible. The withdrawal view still crops part of the formation under the panels.

## Earlier work through 0.11

Twenty bounded jobs ran through the local Antigravity client using the existing Google allowance. The two portrait sheets, 24 civilian lines, the village painting and the refuge painting are in the Godot reference game. The image tool reported Nano Banana without a more specific image model ID.

| Job | Review and integration |
| --- | --- |
| Company 1–12 | Checked each roster ID and its portrait cell against the game. |
| Company 13–24 | Completed the four-column contact sheets. Original bytes and cast records live under `prototype/data`. |
| Alder Brook | The menu shows the original village based on the team's Blender scene. |
| Recovery decisions | The CLI timed out after producing a proposal and validator. The validator passed all 12 choices. The runtime has its own state, gameplay checks and safeguards. |
| Refuge | The same village at blue hour appears in the ridge journal. The image was reviewed separately and in the release build. |
| Independent logic audit | The review identified potential problems with exclusive ownership of supplies, saving during the 16-second roof repair and insufficient supplies for the first retreat decision. The runtime tests cover all three. |

## Release review

The seventh job compared the three 0.5 images with the journal code and flagged the next-action button, the inconsistent resource name and missing guidance in a camp image. Inspection showed the camp screenshot had deliberately hidden the interface. The live HUD already gave the J shortcut, but it still described an occupied village as a normal working settlement. The 0.5.1 release clarifies that the wagon is stranded and the army reserve is inaccessible, highlights the next action, and uses the same resource name throughout. The release captures and tests were repeated after the changes.

## Current work

8. The mending illustration from Nano Banana accompanies the four repair choices. The 0.6 Godot build now retains a different visible repair after each choice.
9. Neon reviewed six actual game screens. The follow-up pass corrected the countdown, unavailable job controls and the explanation of which materials are needed. We checked the updated screens in the packaged reference.
10. The succession job timed out. It left eighteen usable examples. Six states gave a character both headquarters leadership and active officer control. The [reconciled fixtures](../production/Revolutionary/Tests/Succession/REPORT.md) pass structural checks and five deliberately invalid controls. Neither the fixtures nor the standalone family tests demonstrate live save integration.

11. Gemini 4 Neon High inspected the first three Unreal 4K captures and the Windows guide. It spotted that the guide called the right panel “supply” while the HUD says “Field command”. The revised instructions name the three monitored rows and explain how X changes function when the road opens. The review also flagged the rigid 4-by-6 standing group for a future animation pass.

12. Gemini 4 Neon High reviewed four native 4K images with the Windows guide. It identified an ambiguity in the retreat shortcut. The live desk code confirms that **N** opens a choice, **Esc** resumes defense and either **Y** or **U** commits to a different withdrawal. The packaged guide now explains the distinction. The Work Book shows Jonas as fourth on the shift but only three people are clearly visible in the yard image. A character can walk behind the shed. The guide explains how to rotate the camera and identify the shift. The camera still needs a way to follow the selected worker by name. The wagon still needs a driver, and the officer view needs a clearer indication of the objective time.

13. Gemini 4 Neon High reviewed five 4K frames after a retry with the exact filenames. It read “Jonas Fiske” over the worker and “30s remaining” with 3 of 60 progress in the 0.8 officer view. We checked these against the original game frames. It found better separation between the road and the woods than in 0.7. The pale tufts can distract from people in the middle distance. The next color pass should vary the greens and check readability at ground level and from the command camera.

14. Gemini 4 Neon High read four in-game 4K views of the funds path in the first 0.9 candidate. It connected the fare to Jonas's farm work and Daniel's later agreement. It questioned whether the general could help when the player's food was low and why a 25-second agreement showed five seconds. The final candidate shows signed costs, the general's separate food and fit crew, and the remaining time including travel. Unreal loads two portrait sheets for the 24 companions and paintings of the village and refuge. We reused the approved images for this chapter.

15. Gemini 4 Neon High inspected the packaged driver, unloading, turn, home and agreement frames. It read Daniel's independent stores as 28 food against a requirement of 7 and saw five seconds left of 25. The driver stands out against the cargo and the house roof is clear of the team. On closer inspection the reins form a conspicuous angle above the far horse and the turn reaches the grass. The review also questioned the low crossbar. A still image cannot settle clearances throughout the stride. Check the moving harness with a side camera before changing it.

16. Gemini 4 Neon High reviewed five native 3840 × 2160 frames from the packaged 0.10 game. It read the two late-shift rates, the six loyalty points gained by sending Jonas home, the choice of 45 seconds or 4 food for recovery, and the change in morale from 88 to 66. The reviewer could not tell whether calling Amos costs loyalty. The six-point loss happens when Jonas is hurt. Calling Amos is free. The book does not show the current food reserve beside the care button. The opposing group is partly hidden behind the command panel. These are interface issues to address. The four live checkpoints and movement tests give separate evidence of the moving encounter. No new generated images were required for the chapter.

17. The 0.10.1 five-frame follow-up in Gemini 4 Neon High timed out after 140 seconds without a usable response. We inspected the package images ourselves. The revised watch sits below the people in the officer view, and the commander can see the full deck and issue orders in the area previously occupied by the left panel. The right panel still hides some of the far approach. The injury screen now explains the loyalty loss and free replacement separately.
18. A focused retry on the 0.10.1 care image returned all three values correctly. There were 271 village food, 4 needed for immediate care, and 45 seconds left for natural recovery. Only that image was reviewed on the retry.

19. Gemini 4 Neon High read the two packaged survey views in the 0.11 candidate. It identified Gideon Wheeler, Daniel Avery, 60 seconds, 30 timber, 15 funds and four more workers. It flagged the barn overlap that the original fence warning missed. The current check reports the existing building first. The independent frontage sweep tested the actual costs and paths in C++.

20. The final 4K delivery and timber-frame review used the same Neon model. It read the change from 38 to 9 seconds remaining, both names and the decline in carried food from 33 to 31. The frame peak and both builders in the cart shot were clear. The lower strip clipped a builder’s legs at the frame. Neither character grips the cart. The M label alone left the reviewer unsure if visiting camp actually moves the company. The camp order suite tests the real courier, march, inventory transfer and reload.

## Antigravity branch

The external mailbox patch reproduced commit f97f0ac locally. GitHub assigned [21ffe54](https://github.com/burnzzzstock-ops/Revolutionary-/commit/21ffe549dcead8e15c0c9e7e24f05a38aa2c28cb) to the same tree and parent on [feat/locked-decisions-v06](https://github.com/burnzzzstock-ops/Revolutionary-/tree/feat/locked-decisions-v06). All eleven portable C++ programs passed, including 68 checks for the proposed rules. Three Windows release tests errored on that snapshot. It lacks the runtime notices, and one new preflight fixture uses a folder before creating it. A private combination with the notices, a created test folder and both test lists passed thirteen portable programs and twenty-one packaging tests. The feature branch remains an exact content reference. Reconcile the overlapping family and time rules before integration. Keep 5.8 in a separate copy.

## Next assignment

Check a resident's departure, arrival, request for relief and first full shift against the payroll and stores at the same simulation ticks. Compare a covered job with an empty one. Test a worker who is recruited during a trip. Give names, travel times and a minimal reproduction if the register disagrees with the people in the street. No background job is scheduled by this report.
