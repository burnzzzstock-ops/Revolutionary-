# Prototype validation

Validated on the development Windows PC with Godot 4.7.2. See `PERFORMANCE.md` for hardware, scenarios, limitations and measured timings.

## Automated checks

- Campaign: 63 assertions covering production, workforce, construction, recruitment, supplies, route disruption and atomic save validation.
- Battle: ammunition and reload, casualties, controlled officers, movement, deterministic JSON continuation, malformed snapshot rejection and separation of 15,000 opposing troops.
- Economy/battle integration: 29 assertions covering recruitment, interrupted deliveries, army-to-soldier cartridge transfers, fired ammunition, casualties, wounds and a combined save.
- Main scene: 35 assertions covering repeated roster rebuilds, fractional ammunition conservation, post-casualty recruitment, dead-officer selection, real save/load, pending orders and inconsistent officer identity/team rejection.
- Scene smoke: creates a village, advances production, begins a defense, dispatches an order, enters and leaves officer view, saves, changes live state and verifies that reload restores it.

All suites passed. The Windows release executable also completed the scene smoke successfully; its checks are explicit runtime conditions, so they remain active when release builds strip GDScript assertions.

## Visual verification

Captured and inspected the actual exported Windows executable's village/command interface, officer view and seven-start selection menu using the RTX 5090 renderer. Corrected overexposed terrain lighting, road winding, officer spawn positions and control-panel visibility in first person.

## Limits

This validates an early playable prototype, not a finished campaign or AAA release. Tests do not establish historical fidelity, full-world streaming, sophisticated formation tactics, realistic ballistics, finished art, production AI, occupation recovery, or finished-game performance with 15,000 soldiers. Those remain explicit roadmap milestones.
