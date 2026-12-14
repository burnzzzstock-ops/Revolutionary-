# Family and time domain candidates

`Domain/CampaignClock.h` and `Domain/Family.h` are portable C++17 candidates for the decisions in [`docs/SLICE_DECISIONS.md`](../../../docs/SLICE_DECISIONS.md). They are tested in isolation and are **not connected to the current gameplay, UI or runtime save format**. Existing campaign records and behavior remain unchanged. No Unreal execution is claimed.

Run all twelve CPU-only programs from the production project:

```powershell
.\Tools\Test-Portable.ps1 -Compiler (Get-Command clang++.exe).Source
```

The runner rebuilds with strict warnings, exceptions and RTTI disabled, then statically links each program. `ClockTests` and `FamilyTests` use only the domain headers, without linking the gameplay or interface implementations. Use `-OutDir` to place build artifacts elsewhere.

## Shared time and travel

`rev::time::Clock::advance` converts real seconds once: normal campaign play advances twelve world seconds per real second; combat advances one. Speed and pause apply at this boundary. Every subsystem should consume the same `Frame`. `Cursor` rejects duplicate or skipped frames, preventing repeated production or delivery updates. World deadlines use `world_seconds`; physical movement uses `motion_seconds`, avoiding a second calendar multiplier on walking velocity.

`Traveller` maintains playable and historical route coordinates with a smooth, invertible full-scale → 10:1 → full-scale mapping. Its fixture profile is not authored geography. Keep engine actors in playable metres and convert to centimetres only in the Unreal adapter. Place settlements and encounters in full-scale zones; changing combat context must not rescale positions. Tests cover both travel directions, continuous boundaries, timestep independence, mode switches and fractional save continuation through transitions.

Clock/travel snapshots are typed candidate records. A future aggregate save must persist clock, profile, traveller and consumer cursors together and validate all of them before replacing live state. No production codec section was added here.

## Founder, wounds and succession

`rev::family::Household` uses the existing native member IDs and `Role`. Elias is reserved ID −1 outside the personal band, council/no officer is 0, and the current seed's Nathaniel is 1. Initial zero-health legacy records remain permanently dead. New wounds, captivity, recovery and death use distinct states and accepted event history. Wounded and captive companions retain their company places; unavailable people cannot simultaneously work, lead, be possessed or join an independent force.

Commands use increasing sequence IDs. Explicit founder exposure precedes field incidents; the host must show `warning()` and obtain the deliberate decision. An eligible Nathaniel takes priority, then eligible officers, then the council. Temporary incapacity permits regency; death makes succession permanent. Independent generals cannot be recalled by succession. Recovery deadlines are processed in date order, so fast-forward and split updates agree.

The future host owns roster, inventory, encounter outcomes, paid commission terms and byte serialization. Apply family events within the same copied aggregate transaction as those systems. Feed `advanceTo` the authoritative absolute whole world second, retaining fractional time in the shared clock; do not round each frame independently or convert real time again. Restore family state by replaying its initial ledger and events, then reconcile it with the native roster before committing. Care demand is reported, not automatically deducted from the existing economy.

`FamilyTests` covers exposure, office/control transfer, regency and permanent succession, evacuation, capture/exchange, work reservation, independent authority, the 100-person cap, legacy deaths and atomic replay rejection. Controller wiring, codec migration and in-engine validation remain separate integration work.

Verified with LLVM-MinGW clang 23.1.7: all twelve portable programs passed, including **601 clock/travel checks** and **189 family checks**. The imported headers and their test sources match the independently tested candidates byte for byte.
