# Revolutionary save format · RVSL 1, Village 1/3/4/5/6/7/8/9/10/11/12

## Winter share

An active winter share adds `ALDER9 WINTER-1` and a decimal byte count on
separate LF-terminated lines. The `WINTER-SHARE 1` ledger occupies exactly
that many bytes (1–2,048). One complete generation-one ALDER8 RVSL record
follows it. Only the outer generation rotates. Stories without an active
share keep their earlier encoding. The inspector requires a native verdict
before reporting the share size and nested promise. A future version in
either ledger or any nested record blocks writes to both slots.

## 0.22 · The second visit

Opening the second request at Orchard Ridge adds a single outer `ALDER8 PROMISE-1`
line. The next line gives the decimal byte length of the `RIDGE-PROMISE 1` ledger
(up to 2,048 bytes). Exactly one generation-one RVSL record containing ALDER7
follows the ledger immediately. Only the outer generation rotates. Earlier
stories retain their original encoding until the request opens.

The ledger preserves the opening tick, attempts, companion ID, hunger at opening,
Reed and Vale responses, outcome, pledge, baseline and receipt trade counts,
prior support, award, funds and loyalty paid, and the general's ID, force,
request serial and reply. Use `--native` with the current InspectSave build for
a verdict. Future versions protect both slots. A damaged copy can be recovered
from its verified companion without applying a partial ledger.

## 0.21 · Orchard Ridge

Village 12 preserves travel on the branch road. Immediately after the formation
row, `RIDGE 1` records progress in ticks (0–944), the closure flag, the returning
officer ID or zero, and a count followed by up to 96 waypoint pairs in metres.
The native reader verifies the route and party positions. When the party and
orders leave the branch and no branch state remains, older village formats
remain canonical.

An active orchard account adds an outer `ALDER7 ORCHARD-1` line, a decimal
ledger byte count on its own line, the exact `ORCHARD 1` ledger bytes and one
generation-one RVSL story from ALDER1 through ALDER6. The 25 ledger fields
track the visit, choices, workers, repair, stores and trade. The account can
persist at home after the party returns. A journey alone requires no account.

Use the current native InspectSave with `--native` for both formats. Python
displays the verified fields after native validation. Earlier records with
neither travel nor an orchard account keep their original encoding.

## 0.20 · Standing grain orders and household aid

An active standing agreement adds one `ALDER6 HARVEST-CONTRACTS-1` wrapper. Before activation, earlier chapter and harvest saves retain their existing wrappers. The RVSL binary framing and rotating journal generation remain unchanged.

The outer body contains the header and LF, a canonical decimal ledger byte length and LF, exactly that many `HARVEST-CONTRACT 2` bytes, then one complete generation-one RVSL containing `ALDER5 HARVEST-1`. There is no separator between the ledger and the binary child. The ledger limit is 24,000 bytes. Recursive order wrappers, missing farms, stale clocks, invalid receipts and noncanonical encodings are rejected by the native codec. Future outer, ledger and nested versions remain unsupported rather than eligible for overwrite.

Real relief credited to Mill Hollow uses `MILL 2`. It contains every `MILL 1` field in the same order, followed by `donatedFood`. Its food balance includes seed food, four food per trade and donated food, less household consumption. `MILL 1` remains the exact encoding while donated food is zero. The contracts, physical courier, receipts and Mill aid must be decoded together by the live native domain. The Python tool does not implement a second accounting system.

`validate.py` requires the current `InspectSave` for all ALDER6 and MILL 2 verdicts. It checks these exact input bytes in a disposable file, then unwraps only for read-only reporting. The report retains the nested personal pack fields and exposes the Mill version and donated food. A checksum alone does not certify a receipt or prove the player earned its goods.

Run the dedicated suite after the native `OrdersJournal` program has emitted real fixtures into a disposable directory. Supply an inspector compiled from the same source.

```powershell
python -B Schemas/test_orders.py --native <InspectSave.exe> --fixtures <OrdersJournal-fixture-directory> --scratch <temporary-directory> --legacy Schemas/interrupted.sav Schemas/succession.sav <prior-harvest.sav>
```

The suite verifies actual positive records, journal generations, the native-validation requirement, old journals, packed inventory reporting, repaired-checksum receipt and aid mutations, recursive/truncated payloads and future nested versions. It rechecks every input's original bytes afterward. `Schemas/test_validate.py` remains the broader Village and earlier-journal suite. Neither suite rewrites the committed `.sav` fixtures.

## 0.17 · War Council

Before the Council opens the chapter retains its ALDER1 or ALDER2 format. After the sixth petition and a resolved defense, pressing **7** creates one regional state inside the existing rotating journal. A future format is protected from overwrite, including an unknown inner regional or village version.

The outer RVSL body starts with ASCII ALDER3 COUNCIL-1 and LF. A second line contains the ledger length in bytes, last native support, last native defense and clock fraction separated by single spaces, then LF. The next bytes are a canonical REV-WAR 1 record of at most 128 KiB. The remaining bytes are exactly one generation-one RVSL containing ALDER1 or ALDER2. The regional legacy payload must be empty. No recursive council or standalone WAR-LAB-1 record is accepted.

Each local simulation tick contributes 12 twentieths of a campaign second in peace and one during a live defense. A paused tick contributes nothing. A month comprises 30 days. Explicit Council turns settle only the remaining part of a month and reset the fraction. Native village ticks hold in the book. There is no duplicate local harvest, general recruitment or wage charge during a turn. A regional shipment debits the native store once. A suspended road holds undelivered cargo. Each new settled encounter updates Massachusetts once. An unresolved defense holds the month boundary.

The native reader verifies both checksums, exact lengths, canonical round trip, household and army links, current independent identities, cargo, counters and outcomes. Run WarJournal and the schema suite with a matching InspectSave executable. The Python report requires the native reader for this format.

## Village 10 · ordered company movement

New chapters set `orderedMarch=true` and write version 10. The next line after the header is exactly `FORMATION 1`. All version-9 sections follow, including empty WATCH, HOME, SITEWORK, SITEPOSE, CARE, LABOR and RESIDENTS records where applicable. Missing, false, unknown or noncanonical formation markers are rejected atomically.

Versions 1 through 9 load with `orderedMarch=false` and keep their previous movement rules. Their existing geometry and household migrations remain unchanged. Legacy chapters continue to use the smallest earlier layout that describes their state. The movement flag is never inferred from positions and loading does not reposition the company. ALDER1, ALDER2, RVSL framing and two-slot generations are unchanged. Future village versions remain protected from overwrite.

Run `FormationCodec` for new and legacy round trips, per-tick replay, malformed markers and future nested records. `validate.py` requires the current `InspectSave` for version 10 and reports `ordered_march`. The schema suite checks an actual native-generated version-10 record and repaired-checksum mutations.

## Village 9 · adjustable timber yards

The writer uses version 9 for an active timber yard or a finished lumber workplace away from its original indexed site. The ordinary building record already includes the center and staffing target. A finished yard exactly on its original fixed lot can use an older layout. Earlier buildings stay in place.

After HOME and before SITEPOSE, read the following line, then exactly the indicated number of x y lines.

```
SITEWORK kind deliveryTicks pointCount
```

Kind 1 is an active timber yard, with two named builders, a route of 2 to 12 points from the store to the delivery apron and 1 to 3,600 travel ticks. Its 600 assembly ticks follow the delivery. An inactive site or a house uses kind 3 with zero delivery ticks and zero extra points. The standard house timings remain unchanged. Version 9 always includes the CARE and RESIDENTS records, even when no request or household exists.

The native inspector checks these against the world, labor register, stage and calculated poses. A matching checksum alone cannot establish that a route, delivered quantities or people are valid. The test runner creates six disposable records with YardJourney. They cover both journal generations, a village with no new residents, a paid substitute and a worker back on duty. The mutation suite recalculates the envelope checksums to exercise the validation inside them.


## Village 8 · care and temporary cover

The outer RVSL envelope and ALDER1/ALDER2 wrappers are unchanged. Until a household request is opened, the writer still chooses the prior minimal layout. Once opened, the village uses version 8. The only new row follows SITEPOSE.

```
CARE phase worker relative cover lot returnLot target started decided remaining resolved choice
```

Phases 1 through 7 mean requested, walking home, at home, returning, complete, refused and evacuated. Positive identities name registered adults. Zero means no substitute. The first two people share a home. Choices 1, 2 and 3 mean leave, paid cover and refusal. Choice 0 records a pending or interrupted request. Times use simulation ticks. The home clock lasts 600 ticks from actual arrival. The normal paths and household histories carry the identities in transit.

During phases 2 and 3 the caregiver and relative occupy two slots ahead of the away shift and service tail in the labor register. Any construction crew sits ahead of them. All four are still fed. Arrival and release change who supplies each plot. Use the current native inspector alongside validate.py to verify these constraints and the exact bytes before reporting a record as valid. Test-Portable.ps1 builds CallJourney, which can write two disposable generations to unused paths for test_validate.py.


A slot is one RVSL record. Village writes version 7 for residents of completed custom houses, or 6 for an active first construction site. Otherwise it preserves the earlier selection exactly, using version 5 for a victory clock or shift duty, version 4 for managed staffing, or version 3 for default staffing. It also reads version 1. Version 2 is unsupported. Native Village records always use generation 1. The journal rewraps the payload with the next generation number and reverses that operation on load. The optional `ALDER1` story payload has its own intentional inner Village record.

## Binary header

| Byte offset | Encoding | Rule |
|---|---|---|
| 0 | ASCII, 4 bytes | RVSL |
| 4 | little-endian u32 | 1 |
| 8 | little-endian u64 | Positive sequence local to this campaign |
| 16 | little-endian u32 | Body length from 1 through 8,388,608 bytes |
| 20 | little-endian u32 | CRC-32/ISO-HDLC of bytes 0–19 followed by bytes 24 through EOF |
| 24 | Body bytes | Exact declared byte count, no trailing bytes; ASCII for Village, mixed for Story |

The binary layout is also in `record.ksy`. CRC detects accidental corruption. Anyone with a file editor can recompute it. Neither CRC nor a valid snapshot proves the player earned a particular inventory. Verify conservation by comparing simulation states before and after the same transfers.

## Body in read order

Use LF after every row, single spaces between tokens, 0/1 booleans, decimal counts, classic C++ locale, 17 significant digits for doubles and std::quoted for printable ASCII strings of 1–256 bytes. Coordinates are metres and clocks are 20 Hz simulation ticks. The native parser reserializes the candidate and compares the bytes. The Python inspector independently checks legacy structure and relationships, permitting equivalent decimal spellings for its standalone 1/3/4/5 inspection. Every version-6 verdict additionally requires the current portable native codec, including exact canonical bytes and derived positions.

| Row | Fields in order |
|---|---|
| Schema | `RV-VILLAGE 7 massachusetts founder "Elias Mercer"` or the matching header for versions 1, 3, 4, 5, 6 |
| Campaign | ticks, paused, slow, officer, support, cooldown, defense, raid, pressure |
| Crossing (versions 5 and 6) | `WATCH heldAt duty lot seats cover rest` |
| Construction (versions 6 and 7) | `HOME x y elapsed crew0 crew1` |
| Derived construction positions (versions 6 and 7) | `SITEPOSE cartX cartY crew0X crew0Y crew1X crew1Y` |
| Movement | band x y, current destination x y, pending target x y, delay |
| Wagon | wagon tick, blocked, trips, priority |
| Four stock rows | town, army (stationary camp), cargo (wagon), pack (personal carried aggregate); each with food, timber, funds, arms, ammunition. Version 1 has only the first three. |
| Carry fractions | town food, timber, funds, arms, ammunition, personal ration fraction in thousandths, each 0–999. The last C++ field retains its historical name `armyFood`. |
| Buildings | count, then kind, x, y. Versions 4–7 add target as a fourth field. Versions 6 and 7 permit validated custom-position houses after the original six plots. |
| Workforce (versions 4–7) | `LABOR 136` followed by exactly 136 civilian IDs on one row, immediately after buildings |
| Residents (version 7 only) | `RESIDENTS n` and one record per resident, followed by that resident’s waypoints and history |
| People | count, then each person's row followed immediately by their history rows |
| Person | id, local, health, loyalty, force, role, issuedAmmo, x, y, name, trade, trait, relation, history count. Version 1 omits issuedAmmo. |
| History | One quoted event per row, 1–4096 events per person |
| Forces | count, then three rows per independent force |
| Commission | founding member ID, founded tick, funded, quoted objective |
| Stores | same five stock fields |
| Strategy | force, leader, lastTick, metres, returning, foodDebt, hireClock, mission, need, lastSerial, petition, answer, commitment |

## Identities and validation

- Person IDs are positive, contiguous and append-only in the current domain. Keep them unchanged when a member moves to another command. IDs 1 and 2 identify Nathaniel Mercer and Isaac Ward even if a different person takes their office. The founder has the separate key `founder`. ID 0 means overhead for control and the personal company for ownership.
- Roles 0 through 3 mean companion, lieutenant, sergeant and general. At most one personal lieutenant and one personal sergeant may serve. Only these two offices confer first-person eligibility. Personal strength is at most 100. The 5,000-record ceiling applies to this slice's serialized roster.
- Force.leader is the founding commission key, also stored in Member.force and strategy.force. The strategy leader is the current general and must belong to that same command. A deceased founder keeps the historical general role. Until the next one-second update a newly fallen acting leader may still occupy the strategy field. A living founder remains in command. Each force retains at least seven records, with up to 24 living allies.
- Health ranges from 0 to 100. At zero a permanent record keeps its identity, location, history and last office. Only living members consume rations, recover, march or count towards an active office or strength. Officers eligible for direct control must also have force 0. An independent survivor cannot return to direct command by succeeding a general.
- The unchanged 13 strategy integers include last request serial, petition (0 none, 1 protect, 2 patrol), response (0 none, 1 agree, 2 trust, 3 shortage, 4 danger, 5 no survivors) and 0 to 25 seconds of commitment. An old reader can reject these newly accepted values. Keep backups separate when testing across builds. The new reader accepts both original fixtures without rewriting them.
- Test with `python -B Schemas/validate.py Schemas/interrupted.sav Schemas/succession.sav`. The latter records three deaths, a replacement lieutenant, a successor and a political request. The normal preview defense still applies nonfatal wounds.
- All inventory values are whole nonnegative counts. Cargo holds at most 12 food and 80 ammunition. At ticks 1–439 at least one is present. At tick 0 and ticks 440–879 cargo must be empty. The blocked flag freezes progress. Reload never repeats dispatch or delivery. Army limits are 600 food and 1,800 ammunition. Independent stores contain only food and ammunition.
- Pack limits are 600 food and 1,800 ammunition; its other fields must be zero. Each member's `issuedAmmo` is 0–12; every independent member must have zero. The sum across **all** members, including fallen members, cannot exceed pack ammunition. These allocations are already part of the pack total: never add them again. A fallen member's allocation stays reserved. Commission transfers actual issued balances once into that independent force's stores, then clears the members' personal allocations. Stationary army stock cannot supply remote encounters or personal ration consumption.
- One pending movement order belongs to the personal company. Delay zero means inactive. Preserve target and remaining ticks during pause. Delay is limited to 108 ticks. All band, destination, pending and member positions must be within x −48..86, y −40..40 and satisfy `x <= 32.62 || x >= 43.38 || abs(y) <= 1.12`. This includes the 0.38 m actor radius around the 33..43 m river and 3 m deck. Building lots retain their separate fixed-position check. A stale target with no delay never reissues an order.
- Defense states 0–3 are quiet, approaching, won and lost. Resolved defenses finish on tick 900 at the 60-point threshold. The original six buildings retain their kinds, positions and placement order. Later buildings retain their fixed lots unless they are validated version-6 custom houses. Stock fractions, force clocks, wagon serial, support and cooldown survive continuation.

## Managed workforce and names

Version 4 requires at least one staffing override or a changed worker order. Versions 5 and 6 include the same staffing rows even when all values are defaults. Every building retains the full row, including houses. Target -1 means full original staffing. Overrides range from 0 through capacity minus one. Farm capacity is 3, lumber and workshop capacity is 4, and house capacity is 0. Houses therefore permit only -1. Versions 1 and 3 initialize all targets to -1 and the identity register.

### Version 7 households

Each completed custom home has four adult civilian IDs. After the workforce row, each resident stores ID, home lot, age, company member ID or zero, destination lot or −1, elapsed and total travel ticks, waypoint count, history count, then five quoted strings for name, household, relation, trait and trade. Each waypoint uses one x/y row. Each history event uses a separate quoted line. Destination and elapsed time share the fixed simulation clock. Enlistment links the civilian and company registers without freeing the ID for future residents.

The old version 6 format did not store those personal records. The loader checks the original format before deriving a household from the civilian register, keeping existing service names. The next save writes version 7. The completed-village6.sav fixture was emitted with the Windows 0.11 HomesteadTests built from 448ec84. Like version 6, a version 7 verdict requires the current native inspector. Unknown newer records remain protected.

### Version 6 homestead

Version 6 always includes `WATCH`, followed immediately by `HOME` and `SITEPOSE`. A zero victory clock and Normal duty are valid when construction or a completed custom house requires version 6. Writing version 6 with neither an active site nor a custom-position house is noncanonical and rejected.

`HOME` stores the centre, elapsed simulation ticks and exactly two distinct civilian IDs. An active site has elapsed 0–1,199, no greater than the saved campaign tick, and IDs 1–136. Its centre must be west of the brook at x −43..28 and absolute y 11..35. Those bounds alone do not establish a valid plot. The native geometry rules additionally protect footprints, entrances, depot access, work sites, planted fields, future fixed lots, the main wagon turnout and the handcart delivery route. A completed custom-position building must be a house after the original six plots and pass the same geometric rules. An active site requires room below the sixteen-building limit.

Let `end = 136 − local_recruits − away`, where local recruits exclude the initial 24 and `away` is one for sheltered or injured Jonas. The two construction hands must occupy `laborOrder[end−2]` and `laborOrder[end−1]` in that order. They reduce available labor by two and remain separate from the military service tail and Jonas's reservation. Their identities cannot be duplicated, exchanged or silently replaced during load. An inactive site has zero position, elapsed ticks, crew IDs and all six pose coordinates.

`SITEPOSE` is redundant verification data, not a second mutable state. The native codec recomputes the handcart and both crew positions from HOME, including the route turns and arrival transition, then requires an exact canonical re-encoding. A CRC-repaired altered position or an equivalent noncanonical numeric spelling is rejected. It never relocates people based on the supplied pose. Delivery occurs at 600 ticks, frame raising begins at 900, and completion at 1,200 removes the active site and appends the completed house. These markers do not add inventory during load.

The Python inspector reports `home_active`, `home_x`, `home_y`, `home_elapsed`, `home_crew`, `home_cart`, `home_crew_positions`, `custom_homes` and `available_civilians`. It checks the row layout, IDs and reserved register positions itself, then requires a successful live native `InspectSave` verdict for the geometry, full cross-record constraints and exact canonical bytes. Without the native executable it exits 2 with `NATIVE VALIDATION REQUIRED`, never a partial PASS.

```powershell
python -B Schemas/validate.py <homestead.sav> --native Tests/build/InspectSave.exe
```

`REV_INSPECT_SAVE_EXE` can supply the native executable instead of the option. `--scratch <existing-folder>` chooses where disposable candidate bytes are checked. The candidate copy is removed afterward and original saves are never written. A supplied native inspector also checks legacy records canonically. An inspector that does not support v6 reports unsupported rather than validating a partial record.

### Version 5 crossing watch

The inspector reports `held_at`, `duty`, `shift_lot`, `shift_seats`, `shift_cover` and `shift_rest`. At least one of heldAt and duty must be nonzero. A positive heldAt is the absolute victory tick from 900 through the saved clock inclusive. It requires a won defense. Older saves have no victory timestamp and do not replay the withdrawal.

Duty 0 (Normal) requires lot -1 and zero seats, cover and rest. Other duties reference an existing zero-based lot and original seat count from 1 through its job capacity. Cover is zero or a civilian ID from 1 to 136 other than Jonas (3).

| Duty | Additional rules |
|---|---|
| 1 Shelter, 3 Hurt | Reserve civilian 3 at zero-based index `135 - local_recruits`, immediately before the service tail. Exclude that hand from available labor. |
| 2 Late, 6 Finished | Farm or lumber site with no relief ID. Finished can survive a defeat, including withdrawal or occupation. |
| 4 Returned, 5 Healed | End the reservation. A recorded relief ID can remain as history. |

Only Hurt has a positive rest timer, from 1 to 900 ticks. It requires an active or resolved defense. Other duties have zero rest. On page 4 of ALDER1, the first injury checkpoint occurs at raid tick 500 (25 seconds). With recovery disabled, a lost defense can be retried on the same page. Before tick 500 the inspector accepts Hurt only if the current raid began at or after campaign tick 1,340 (`ticks - raid >= 440 + 45 × 20`). This allows time for delivery and a prior defeat. A standalone Village record or a page 6 rematch can carry an earlier injury from raid tick 0. The remaining recovery time survives the restart.

In ALDER1, shifts begin on page 4. Shelter ends on victory and Late ends on defeat. Neither remains active on pages 5–7. Returned, Healed and Finished require a defense beyond Quiet.

The `LABOR` row is a complete permutation of IDs 1..136, including current workers, future households and the retained service tail. These are civilian identities, separate from companion IDs; a companion casualty with the same numeric ID does not remove a civilian. Duplicate, missing or out-of-range entries are rejected. The inspector reports `staffing_overrides`, `worker_priority_changed` and `civilian_register`.

For each local companion after the initial 24, count its zero-based local-only ordinal in roster order, including casualties and independent members. Its reserved civilian ID is `laborOrder[135-ordinal]`. Both the original generated companion name and the permanent civilian name for that ID remain valid. Outside recruits do not consume a civilian ordinal. Loading never renames anyone. The register has 17 given names and eight family names matching `Village::civilianName`; the Python inspector mirrors that exact deterministic mapping.

New Unreal writes use `Revolutionary_Workforce_v1_A/B`. The host may read `Revolutionary_ReturnFare_v1_A/B` only when both workforce slots are absent, and never writes the old prefix. This prevents an older binary from treating a new nested workforce record as damaged and replacing it. A new reader protects both slots when any nested future version is unsupported. If distributing the standalone preview, give its workforce save files the same separation from older releases.

## Legacy reads and geometry migration

A version-1 read preserves its town, stationary army, wagon cargo, fractional balances, identities and history. It initializes pack and every issued allocation to zero; it never duplicates old army stock into personal inventories. After checking canonical legacy bytes, the native loader validates old map bounds and the old water condition `abs(x-38) >= 3.5 || abs(y) <= 4.5` for every band/order/member point. A point already valid on the current crossing stays unchanged. Otherwise, a point within the old deck has y multiplied by `1.12/4.5`; other eligible old-bank points move to x 32.62 or 43.38 according to their side of x 38. It then validates the entire migrated state. Invalid old water or out-of-bounds positions are rejected, not repaired. The next explicit save writes version 3; loading does not rewrite the old slot.

The Python inspector performs the same geometric calculation without modifying files and reports `geometry_migrations`. For its standalone legacy inspection it checks decoded relationships rather than reproducing the C++ canonical-byte comparison. The two committed `.sav` files remain legacy fixtures. For a fresh version-3 fixture, run `Tests/build/Continuity.exe TEMP.sav`, then `python -B Schemas/validate.py Schemas/interrupted.sav Schemas/succession.sav TEMP.sav`.

Run `python -B Schemas/test_validate.py` after the portable build. It uses `Tests/build/Continuity.exe`, `HomesteadTests.exe` and `InspectSave.exe`, or paths supplied by `REV_CONTINUITY_EXE`, `REV_HOMESTEAD_EXE` and `REV_INSPECT_SAVE_EXE`. `REV_SCHEMA_TEST_ROOT` selects an existing scratch folder. The checks retain both legacy fixture hashes, exercise native v3 data and versions 4–5, generate live v6 Village/ALDER1/ALDER2 files, and test CRC-repaired pose, crew, geometry, canonical spelling and future-version mutations. Temporary data is removed and committed saves stay unchanged.

## Optional story envelope

An RVSL body may start with `ALDER1 trail hold leader reply` plus LF, followed immediately by one complete generation-1 RVSL Village-3, Village-4, Village-5 or Village-6 record. Both checksums and lengths must validate. This is the intentional story container, not extra journal framing. The header is at most 50 bytes before LF. `trail` is `-` for empty or 1–6 A/B choices; its length is the chapter page. Hold is 0–240 ticks, leader is zero or a founding general ID, and reply is 0–3 (nonzero requires a leader). The loader also checks farm/recruit/delivery/defense prerequisites, road closures, the final commission outcome and general identity. The inspector mirrors those relationships. Nested story containers are rejected.

The current Story loader requires its canonical version-3, version-4, version-5 or version-6 inner record. A legacy Village record is supported as a standalone Village/journal payload, not as an old Story container. The outer RVSL framing remains version 1. The Python inspector accepts journal generations; native direct `Story::load` and `Village::load` require generation 1.

## Recovery and changes

The 0.6 native chapter adds an `ALDER2 <recovery-content-sha256>` header, LF, the decimal byte length of the recovery state, LF, that exact state, and one complete generation-1 ALDER1 record. The nested Village uses version 3, 4, 5 or 6 according to workforce, watch and homestead state. A disabled recovery feature still writes ALDER1; new-game hosts enable ALDER2. Its state contains outcome/phase, sequential once-only choices and settlement ticks, occupied time, escaped identities, separate camp goods and issued allocations, work assignments and costs, consecutive recapture progress, and repair time. `Domain/Recovery.h` defines the canonical layout and validates all cross-record relationships. `Story::load` prepares a scratch candidate and commits only after canonical comparison. Unknown ALDER versions or recovery content hashes block journal writes; malformed records under the known hash can recover from an intact alternate slot. Recovery introduces cross-record camp inventories, allocations, costs and timers that Python does not duplicate. With `--native`, the inspector requires the complete native verdict before reporting the nested Village and HOME fields.

Without `--native`, ALDER2 first checks the outer RVSL length, generation and CRC, then reports `NATIVE VALIDATION REQUIRED` and exits 2. This is **not** a valid-save verdict or a corruption verdict. A broken outer record still exits 1. Native-supported, fully valid records yield exit 0 and `native_canonical=True`. Native corruption is rejected with exit 1, while unsupported versions, missing inspectors or unavailable native results yield exit 2. If a multi-file invocation contains any rejected record, exit 1 takes precedence over delegation. The inspector never edits an original save or launches an engine. The optional native process is the portable read-only CPU inspector.

Use the production native codec for a complete recovery verdict: unpack the RVSL record, require `Status::Valid`, then call `disk::StoryCodec{}.decode(record.body, scratchStory)`. This also handles an outer journal generation greater than one; direct `Story::load` expects generation 1. Only `Status::Valid` constitutes a pass. `Status::Unsupported` protects newer formats, including future nested village/RVSL versions and different authored recovery hashes. `RecoveryTests`, `RecoveryInterface` and `StaffingCodec` exercise the actual rules; the latter covers occupied camp and recapture with workforce changes. Do not repair or rewrite a save as part of inspection.

After running `Tools/Test-Portable.ps1` with the default output location, run `./Tests/build/InspectSave.exe <first.sav> <second.sav>` from the project root to perform that full native check on one or more journal files. The inspector reads each file independently. Compare generation numbers only after successful validation.

Validate both slots completely, then move one scratch Village into the live world. On save, validate the proposed snapshot, write the alternate slot and read it back. The highest validated generation wins. A sole surviving valid record can restore even if the other slot is unreadable. Writes stop on unreadable slots, incompatible versions, conflicting equal generations, exhausted sequence or two damaged records. If only a damaged record and an unused slot exist, the first new save uses the unused slot.

A previous-generation restore changes memory only. A later explicit save writes a new generation and retains the former newest one. An interrupted write can destroy the older alternate, while the last verified copy stays untouched. A failed read-back is an uncertain write and requires rescanning. This is single-writer recovery with no promise of device-level durability.

Bump the village header for changed field or identity semantics. Bump RVSL for framing changes. The current explicit version-1 migration validates a scratch copy and leaves original slots untouched. Historical Godot schema 2 and Spawn saves have no importer in this package.
