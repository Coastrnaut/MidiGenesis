# Analyze: MG-3687 (spec set backfill, 2026-12-18)

Read-only pass over spec.md, plan.md, tasks.md, contracts/lock.md and the new research.md and data-model.md.

| ID | Category | Severity | Location | Summary | Resolution |
|---|---|---|---|---|---|
| A1 | Inconsistency | LOW | spec FR-002 vs contracts/lock.md | FR-002 lists three lock-check codes; `chart.lock.untraced` appears only in FR-004 and the contract (runner only) | consistent by design; data-model.md separates check codes from the runner refusal |
| A2 | Underspecification | LOW | data-model.md (before the backfill review) | `kind` of a changed occurrence was named without values | fixed in data-model.md (checklist CHK026) |
| A3 | Inconsistency | LOW | plan.md Testing vs tests | The plan names "a planted runner case in cli.chart_review or the review tests"; it is `cli.occurrence_lock_review` | traceable through T011/T014; plan kept |

Coverage: FR-001 T001, T002, T004, T005; FR-002 T001, T003, T006, T007; FR-003 T004, T006, T008; FR-004 T008-T011,
T014; FR-005 T009, T013; FR-006 T001-T003, T010. SC-001 T005, T007, T011, T014; SC-002 T013; SC-003 T005, T007. 9 of 9
covered.

Constitution: no conflict (Qt-free core, offline, deterministic, thin Python wrapper, no rule-hash move). No critical,
duplication or ambiguity finding.
