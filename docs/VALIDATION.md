# Prototype validation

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
