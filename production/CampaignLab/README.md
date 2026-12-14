# Revolutionary · The War Council

This Windows companion lets you finish a strategic campaign after the six Alder Brook petitions. It runs separately from the Unreal village. You can open a completed chapter here and play through either ending. The village cannot load a Council save.

## Start

1. Extract the full War Council folder to a writable location and open **Council.exe**.
2. Press **Enter** for a prepared chapter. It starts with 18 people in your personal company and Isaac Ward leading seven independently. To use your own village, enter the full path to a completed Unreal chapter file instead. You can also drop it on the executable. Use a copy of a `Revolutionary_Workforce_v1_A.sav` or `Revolutionary_Workforce_v1_B.sav` with all six petitions resolved, no occupation and a settled defense. Either generation can be opened. The checks reject an unfinished chapter.
3. Type **help** for the actions, **map** for current stocks and control, or press **Enter** to advance a month. Type **save** to make a numbered Council file in the current working folder. Keep the number. Reopen the program there and type the number at the first prompt. **quit** exits without autosaving.

Input files are opened read-only. Each save uses a new `Council-N.rvw` filename and is read back and verified. Keep these files separate from your Unreal slots. The campaign format is experimental and may change.

## Your first four months

Try these commands one per line after loading a village.

```text
invest all
relief 1
send 1 40 0 20
ask 2 2
next 4
relief all
map
save
```

The distant districts spend 18 timber and 24 funds per farm when they can afford it. Your chapter's town stores are separate from Massachusetts relief stores. The wagon pays 40 food, zero timber and 20 funds from the town immediately. The request asks commander 2 to help the Hudson Valley. Check the commander's number in your own chapter. A request can be refused. Each independent group chooses its course again the following month.

- **Massachusetts** is home. Send goods to district 1 to support local relief and stationed companies.
- **Hudson Valley** links home to Pennsylvania.
- **Pennsylvania**, **Virginia**, **North Carolina**, **South Carolina** and **Georgia** are districts 3 through 7 in that order.

Use `sustain 3` to stop new spending in Pennsylvania. Winter cuts remote food production in half. Each district on relief spends eight food and four funds a month when available. A commander present there draws provisions before relief. Control below 25 means occupation. Cargo waits until the route clears. At 60 control a district counts as held. Hold at least five for twelve consecutive months to secure independence, or lose five to occupation that long for a Crown victory. The earliest decision is month 24. At month 96 four held districts secure independence, otherwise the Crown wins.

## Reproduce a close finish

Start with the prepared chapter. Set `relief 1`, `relief 2`, `relief 3` and `relief 4`. Leave the rest on Sustain and let Ward decide where to go. At months 0, 4, 8, 12 and 16 run `send 1 40 0 20` followed by `next 4`. Save at month 20. Advance with `next 12` until the end. Then reopen that save, send one more identical shipment and repeat. Massachusetts finishes at control 49 without the last wagon and 64 with it. The winner changes in May 1783. These are game outcomes.

## Scope and source

The chapter snapshot supplies the household and company identities, civilian stocks, independent leaders, support and last defense. The local clock stays frozen while the campaign simulates remote agriculture, aid and regional control in 30-day steps. There is no extra home harvest or automatic return of dispatched goods. The seven districts and wagon journeys are abstract. The full 3D travel, physical regional convoys, historical events, live town updates and return to the Unreal scene remain future work.

The source is in `production/CampaignLab` alongside the native game. Run the following from the repository root in PowerShell with an x64 LLVM-MinGW compiler. Use a fresh output directory.

```powershell
.\production\CampaignLab\Build.ps1 -Compiler clang++.exe -OutputDir .\builds\Council-Test
```

The build runs four test programs for regional rules, chapter handoff, recovery and the close finish. It produces Council.exe after all four succeed. The prepared start uses the same six-petition input sequence as the native smoke test.
