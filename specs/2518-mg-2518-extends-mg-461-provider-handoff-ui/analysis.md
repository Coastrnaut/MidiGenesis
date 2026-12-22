# Analysis: MG-2518 (speckit-analyze, 2026-12-22)

Artifacts: spec.md (12 FRs, 4 SCs), plan.md, tasks.md (15 tasks), data-model.md, contracts/handoff-launch.md.

| ID | Category | Severity | Location(s) | Summary | Fix |
|----|----------|----------|-------------|---------|-----|
| I1 | Inconsistency | MEDIUM | data-model.md state moves, tasks T006 | `queued --launch--> running` skips the MG-357 rule that a queued task is started to ready first | Fixed: data model and T006 name queued → ready (system) → running |
| C1 | Coverage | MEDIUM | spec FR-010, tasks | No task asserted the privacy rule for the approval payload | Fixed: T010 asserts the exact data-model keys and no prompt/response/credential/path |
| C2 | Coverage | LOW | spec FR-012, tasks T011/T012 | "candidate provenance output shows the handoff block" had no task | Fixed: T011 checks the existing candidate read-out and the CLI test names it |
| U1 | Underspecification | LOW | spec Edge Cases (budget exhausted), tasks | The budget refusal happens in the role work at send time; the launch's handling was implicit | Fixed: T010 case: task failed, no retry |

Coverage: FR-001..FR-004 → T005-T007; FR-005 → T004, T008, T010; FR-006..FR-008 → T003, T009, T010; FR-009 → T003,
T010, T015; FR-010 → T010; FR-011 → T002, T007, T010; FR-012 → T011, T012, T014. SC-001 → T007; SC-002, SC-003,
SC-004 → T010. 12/12 FRs and 4/4 SCs covered (100%); no unmapped tasks.

Constitution: no conflict (Qt-free core, offline tests, consent before the first call, no fallback/switch/resend,
privacy, old route). Critical: 0. Ambiguities left: 0. Next: ready for implement by a build agent; the GUI split
needs a new id.
