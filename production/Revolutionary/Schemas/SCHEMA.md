# Revolutionary save format · RVSL 1, Village 1/3/4/5

A slot is one RVSL record. Village writes version 5 whenever a victory clock or shift duty is present. Otherwise it writes version 4 for managed staffing or 3 for default staffing. It also reads version 1. Version 2 is unsupported. Native Village records always use generation 1. The journal rewraps the payload with the next generation number and reverses that operation on load. The optional `ALDER1` story payload has its own intentional inner Village record.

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

Use LF after every row, single spaces between tokens, 0/1 booleans, decimal counts, classic C++ locale, 17 significant digits for doubles and std::quoted for printable ASCII strings of 1–256 bytes. Coordinates are metres and clocks are 20 Hz simulation ticks. The native parser reserializes the candidate and compares the bytes. The Python inspector checks structure and relationships independently and permits equivalent decimal spellings.

| Row | Fields in order |
|---|---|
| Schema | `RV-VILLAGE 5 massachusetts founder "Elias Mercer"` or the matching header for versions 1, 3, 4 |
| Campaign | ticks, paused, slow, officer, support, cooldown, defense, raid, pressure |
| Crossing (version 5 only) | `WATCH heldAt duty lot seats cover rest` |
| Movement | band x y, current destination x y, pending target x y, delay |
| Wagon | wagon tick, blocked, trips, priority |
| Four stock rows | town, army (stationary camp), cargo (wagon), pack (personal carried aggregate); each with food, timber, funds, arms, ammunition. Version 1 has only the first three. |
| Carry fractions | town food, timber, funds, arms, ammunition, personal ration fraction in thousandths, each 0–999. The last C++ field retains its historical name `armyFood`. |
| Buildings | count, then one row per fixed lot with kind, x, y. Versions 4 and 5 add target as a fourth field |
| Workforce (versions 4 and 5) | `LABOR 136` followed by exactly 136 civilian IDs on one row, immediately after buildings |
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
- Defense states 0–3 are quiet, approaching, won and lost. Resolved defenses finish on tick 900 at the 60-point threshold. Buildings retain the seeded lots and their placement order. Stock fractions, force clocks, wagon serial, support and cooldown survive continuation.

## Managed workforce and names

Version 4 requires at least one staffing override or a changed worker order. Version 5 includes the same staffing rows even when all values are defaults. Every building retains the full row, including houses. Target -1 means full original staffing. Overrides range from 0 through capacity minus one. Farm capacity is 3, lumber and workshop capacity is 4, and house capacity is 0. Houses therefore permit only -1. Versions 1 and 3 initialize all targets to -1 and the identity register.

### Version 5 crossing watch

The inspector reports `held_at`, `duty`, `shift_lot`, `shift_seats`, `shift_cover` and `shift_rest`. At least one of heldAt and duty must be nonzero. A positive heldAt is the absolute victory tick from 900 through the saved clock inclusive. It requires a won defense. Older saves have no victory timestamp and do not replay the withdrawal.

Duty 0 (Normal) requires lot -1 and zero seats, cover and rest. Other duties reference an existing zero-based lot and original seat count from 1 through its job capacity. Cover is zero or a civilian ID from 1 to 136 other than Jonas (3).

| Duty | Additional rules |
|---|---|
| 1 Shelter, 3 Hurt | Reserve civilian 3 at zero-based index `135 - local_recruits`, immediately before the service tail. Exclude that hand from available labor. |
| 2 Late, 6 Finished | Farm or lumber site with no relief ID. Finished can survive a defeat, including withdrawal or occupation. |
| 4 Returned, 5 Healed | End the reservation. A recorded relief ID can remain as history. |

Only Hurt has a positive rest timer, from 1 to 900 ticks. It requires an active or resolved defense. Other duties have zero rest. On page 4 of ALDER1, the first injury checkpoint occurs at raid tick 500 (25 seconds). With recovery disabled, a lost defense can be retried on the same page. Before tick 500 the inspector accepts Hurt only if the current raid began at or after campaign tick 1,340 (`ticks - raid >= 440 + 45 × 20`). This allows time for delivery and a prior defeat. A standalone Village record or a page 6 rematch can carry an earlier injury from raid tick 0. The remaining recovery time survives the restart.

In ALDER1, shifts begin on page 4. Shelter ends on victory and Late ends on defeat. Neither remains active on pages 5–6. Returned, Healed and Finished require a defense beyond Quiet.

The `LABOR` row is a complete permutation of IDs 1..136, including current workers, future households and the retained service tail. These are civilian identities, separate from companion IDs; a companion casualty with the same numeric ID does not remove a civilian. Duplicate, missing or out-of-range entries are rejected. The inspector reports `staffing_overrides`, `worker_priority_changed` and `civilian_register`.

For each local companion after the initial 24, count its zero-based local-only ordinal in roster order, including casualties and independent members. Its reserved civilian ID is `laborOrder[135-ordinal]`. Both the original generated companion name and the permanent civilian name for that ID remain valid. Outside recruits do not consume a civilian ordinal. Loading never renames anyone. The register has 17 given names and eight family names matching `Village::civilianName`; the Python inspector mirrors that exact deterministic mapping.

New Unreal writes use `Revolutionary_Workforce_v1_A/B`. The host may read `Revolutionary_ReturnFare_v1_A/B` only when both workforce slots are absent, and never writes the old prefix. This prevents an older binary from treating a new nested workforce record as damaged and replacing it. A new reader protects both slots when any nested future version is unsupported. If distributing the standalone preview, give its workforce save files the same separation from older releases.

## Legacy reads and geometry migration

A version-1 read preserves its town, stationary army, wagon cargo, fractional balances, identities and history. It initializes pack and every issued allocation to zero; it never duplicates old army stock into personal inventories. After checking canonical legacy bytes, the native loader validates old map bounds and the old water condition `abs(x-38) >= 3.5 || abs(y) <= 4.5` for every band/order/member point. A point already valid on the current crossing stays unchanged. Otherwise, a point within the old deck has y multiplied by `1.12/4.5`; other eligible old-bank points move to x 32.62 or 43.38 according to their side of x 38. It then validates the entire migrated state. Invalid old water or out-of-bounds positions are rejected, not repaired. The next explicit save writes version 3; loading does not rewrite the old slot.

The Python inspector performs the same geometric calculation without modifying files and reports `geometry_migrations`. It checks decoded relationships rather than reproducing the C++ canonical-byte comparison. The two committed `.sav` files remain legacy fixtures. For a fresh version-3 fixture, run `Tests/build/Continuity.exe TEMP.sav`, then `python -B Schemas/validate.py Schemas/interrupted.sav Schemas/succession.sav TEMP.sav`.

Run `python -B Schemas/test_validate.py` from the production project. It uses `Tests/build/Continuity.exe` or the binary specified by `REV_CONTINUITY_EXE`. The checks cover both fixture hashes, native v3 data, versions 4 and 5, shift reservations, victory timing, allocations, geometry, story prerequisites and corruption. Temporary data is removed and committed saves stay unchanged.

## Optional story envelope

An RVSL body may start with `ALDER1 trail hold leader reply` plus LF, followed immediately by one complete generation-1 RVSL Village-3, Village-4 or Village-5 record. Both checksums and lengths must validate. This is the intentional story container, not extra journal framing. The header is at most 50 bytes before LF. `trail` is `-` for empty or 1–6 A/B choices; its length is the chapter page. Hold is 0–240 ticks, leader is zero or a founding general ID, and reply is 0–3 (nonzero requires a leader). The loader also checks farm/recruit/delivery/defense prerequisites, road closures, the final commission outcome and general identity. The inspector mirrors those relationships. Nested story containers are rejected.

The current Story loader requires its canonical version-3, version-4 or version-5 inner record; a legacy Village record is supported as a standalone Village/journal payload, not as an old Story container. The outer RVSL framing remains version 1. The Python inspector accepts journal generations; native direct `Story::load` and `Village::load` require generation 1.

## Recovery and changes

The 0.6 native chapter adds an `ALDER2 <recovery-content-sha256>` header, LF, the decimal byte length of the recovery state, LF, that exact state, and one complete generation-1 ALDER1 record. The nested Village uses version 3, 4 or 5 according to its workforce and watch state. A disabled recovery feature still writes ALDER1; new-game hosts enable ALDER2. Its state contains outcome/phase, sequential once-only choices and settlement ticks, occupied time, escaped identities, separate camp goods and issued allocations, work assignments and costs, consecutive recapture progress, and repair time. `Domain/Recovery.h` defines the canonical layout and validates all cross-record relationships. `Story::load` prepares a scratch candidate and commits only after canonical comparison. Unknown ALDER versions or recovery content hashes block journal writes; malformed records under the known hash can recover from an intact alternate slot. The Python inspector is scoped to Village 1/3/4/5 and ALDER1. Recovery introduces cross-record camp inventories, allocations, costs and timers; the inspector does not duplicate those rules or claim partial checks establish validity.

For ALDER2, Python first checks the outer RVSL length, generation and CRC, then reports `NATIVE VALIDATION REQUIRED` and exits 2. This is **not** a valid-save verdict or a corruption verdict. A broken outer record still exits 1. All fully inspected records passing yields exit 0; if a multi-file invocation contains any rejected record, exit 1 takes precedence over delegation. The inspector never edits a file or launches an engine.

Use the production native codec for a complete recovery verdict: unpack the RVSL record, require `Status::Valid`, then call `disk::StoryCodec{}.decode(record.body, scratchStory)`. This also handles an outer journal generation greater than one; direct `Story::load` expects generation 1. Only `Status::Valid` constitutes a pass. `Status::Unsupported` protects newer formats, including future nested village/RVSL versions and different authored recovery hashes. `RecoveryTests`, `RecoveryInterface` and `StaffingCodec` exercise the actual rules; the latter covers occupied camp and recapture with workforce changes. Do not repair or rewrite a save as part of inspection.

After running `Tools/Test-Portable.ps1` with the default output location, run `./Tests/build/InspectSave.exe <first.sav> <second.sav>` from the project root to perform that full native check on one or more journal files. The inspector reads each file independently. Compare generation numbers only after successful validation.

Validate both slots completely, then move one scratch Village into the live world. On save, validate the proposed snapshot, write the alternate slot and read it back. The highest validated generation wins. A sole surviving valid record can restore even if the other slot is unreadable. Writes stop on unreadable slots, incompatible versions, conflicting equal generations, exhausted sequence or two damaged records. If only a damaged record and an unused slot exist, the first new save uses the unused slot.

A previous-generation restore changes memory only. A later explicit save writes a new generation and retains the former newest one. An interrupted write can destroy the older alternate, while the last verified copy stays untouched. A failed read-back is an uncertain write and requires rescanning. This is single-writer recovery with no promise of device-level durability.

Bump the village header for changed field or identity semantics. Bump RVSL for framing changes. The current explicit version-1 migration validates a scratch copy and leaves original slots untouched. Historical Godot schema 2 and Spawn saves have no importer in this package.
