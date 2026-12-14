# Neon succession fixtures

Run python validate.py or python validate.py succession_cases.reconciled.json. The default is the adjacent reconciled file. The untouched original succession_cases.json has SHA-256 175b84c00bf166f8557e84957439e7d89770c7d02d668363d9616bcd6017d765. Exit 0 means no detected conflict, 1 means a broken fixture, 2 means a policy conflict. This is a standard-library fixture audit. It does not invoke C++ or simulate the engine.

All 18 before/action/after records passed the structural and selected semantic checks. The validator caught five in-memory negative controls covering a mutated rejection, double exchange credit, duplicate office, founder POV and dual duty. The original exits 2. The reconciled copy exits 0. A recursive comparison confirmed exactly six changed first_person_officer_id values and no other differences.

## Six conflicts in the original

Decisions §2 excludes double duty. Family.h enforces this through canControl and reconcile. Cases 08 after, 09 before, 12 after and 13 before and after give Nathaniel both headquarters leadership and officer control. Case 10 after does the same for Isaac while Nathaniel is independent. Hand POV to Isaac for the Nathaniel cases and use overhead for 10. The unchanged 09 after-state implies explicitly switching control back to Nathaniel when the founder returns. The candidate does not auto-switch back. Neither choice requires changing the rightful leader. Keeping an office title while serving as regent is valid.

## Adapter gaps and coverage limits

- Cases 05 and 10 capture a fit person directly. Family.h requires Incapacitate and then LostUnrescued. The fixture lacks a duration. Cases 04, 08, 09 and 11 also lack recovery deadlines. The native clock cannot infer a precise recovery tick from health. Dates and elapsed seconds are separate fixture labels, not a tested time conversion.
- Force numbers in 11 and 15 cannot be cast directly. Fixture force_00001 belongs to Isaac, native General ID 2. Resolve commander_id. Cases 10, 11 and 15 use two-person forces as initial states, not evidence for a valid paid commission.
- The fixtures count active enlisted, while native slots also reserve wounded and captive people. The four-person examples do not exercise the 100-person boundary. Independent members are references into the identity registry, never duplicate people.
- Cases 16 and 17 need host-owned exchange receipt IDs and inventory accounting. The native candidate guards sequence and prisoner state only. It also leaves loyalty, household logs, support deltas, exact health, calendar text, visible risk prompts and save codecs to host integration. Legacy 14 must keep its unknown death cause and date.
- No fixture proves save/reload, clock pause, simultaneous deadlines, actual leave from work, post-council appointment, or a non-exchange release. These examples are not a passing native integration suite.
