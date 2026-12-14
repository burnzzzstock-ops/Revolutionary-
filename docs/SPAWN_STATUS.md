# Native Spawn prototype — verified development build

Play: https://www.spawn.co/@burnzzz0/game-2@dev

Final game commit: `138c6776d9dc758ac309df801c2349f639ca0b96`.
Spawn's development compiler reported **“engine: read it, no error.”** No public publication was performed.

Choose one of seven starting regions. Build farms, housing, lumber yards and workshops; recruit local or outside volunteers; protect the physical supply wagon's route; issue depot cartridges; make council decisions; commission a known companion into an independent force; and defend the village against a British raid.

## Controls

- WASD: walk in officer view or move the command camera's focus.
- V: switch command / officer view. Clicking a living companion selects that officer.
- Right mouse button: issue a terrain movement order to the personal band, with distance delay.
- Left mouse button in officer view: musket shot; one cartridge and an 18-second reload.
- P: pause/resume for planning. H: return the focus to the village. Space: jump; Shift: slow walk.
- The muster roll shows permanent names, identity numbers, health, ammunition, courage, loyalty, traits and fallen/independent status.

The personal band is capped at 100 active members. The persistent archive has 512 unique identities and never recycles a fallen person's slot. A commission transfers the companion and six existing soldiers, preserving their wounds, reloads, ammunition and removal from civilian labor. The resulting seven-person force patrols autonomously and cannot be directly ordered or possessed. If its leader dies, the surviving force continues.

## Verification

The final commit passed **20 actual Spawn play checks** across two isolated runs at 1600×900: seven-origin founding; initial 24 members; officer possession, walking, firing, reload and return; council consequences; 100-person cap and cost-free rejection; conservation of 93 personal + 7 independent troops; right-click terrain order; 16-enemy raid spawn; 116 total visual soldier things; visible individual identities; and rejection of possession of the commissioned general.

Pure Node rule checks also passed recruitment costs/labor, promotion conservation, casualty permanence, invalid-input guards, finite depot issuance, interrupted-wagon cargo conservation, council costs, leader-death force survival, all-officer promotion handling, remote-resupply rejection and 512 unique names. Run `node rules-and-checks.mjs` from this folder; it contains the exact pure rule source and checks from this build.

The two `play-*.js` files are official Spawn play scripts. From the connected game checkout, pass their contents to `spawn play --seconds 29 --glass 1600x900`. The cap test deliberately supplies abundant resources inside its isolated fixture. The three JPGs here show the normal starting economy, not that fixture. The final screenshot reports contained no UI overlap warnings.

Campaign data is stored on Spawn's `per: player` thing with typed fields and fixed arrays, following the official server/player reference. This provides the platform persistence mechanism; a separate disconnect/reconnect durability test was not performed. The tests ran in isolated worlds and did not alter the creator's live campaign.

## Current boundaries

This is a playable mechanics prototype with procedural sketch geometry. Seven origins share one continuous terrain space, but the world is not yet a geographically reconstructed map of the thirteen colonies. Only the selected origin's village is instantiated. The game does not yet contain historical campaigns, full founder genealogy, occupied-city retreat/reconquest, diplomacy, mature pathfinding, building obstruction for gunfire, bayonet fighting, weapon/reload animation, sound or production art. Food stockpiles and a movable supply wagon are implemented, while shortages and independent-force resupply need fuller consequences.

The repeatable encounter has **16 British raiders**. Rendering 116 soldiers in the cap fixture is a functional check, not a performance benchmark. **5,000 combined battle participants remains an ambition, not a proven Spawn capability.** The independent Godot/native prototype is a separate implementation and is not automatically imported into Spawn.

`campaign-definitions.json` exports portable names, traits, statuses, scope and region definitions. These are fictional identities and compressed location markers; an engine-specific adapter is still required.
