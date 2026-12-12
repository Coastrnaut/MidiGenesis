# Analysis: MG-1127 (spec.md, plan.md, tasks.md)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | T002 | The song hash field of the golden was named loosely ("or the report's song hash field"). | Fixed: `report.final.hash`, and each variant runs twice so a non-deterministic value is caught before it is frozen. |
| I1 | Inconsistency | MEDIUM | spec US5 AS2 vs research R7 | The spec said "default options"; R7 fixes windows, repairs and critique for the golden runs. | Fixed: US5 AS2 names the same options as R7. |
| C1 | Coverage | LOW | FR-008 | Defaults identity is proven on local mock runs only; a Claude ring mock run now needs `--song-cap-usd`, so it has no "no new option" form. | Accepted: the Claude path differs only by the new refusals; the wire request bytes are unchanged (no request text edited). |
| D1 | Dependency | LOW | Assumptions | The credit gate value (800) comes from the lane rules in deviations items 43/48, not from a product constant. | Recorded as a fixed constant with an owner-amendment note (clarification 1). |

Coverage: FR-001 T006-T007; FR-002 T008, T016; FR-003 T009-T010; FR-004 T012-T014; FR-005 T011-T013; FR-006 T004-T005,
T015; FR-007 T017-T018; FR-008 T002-T003, T005; FR-009 T014; FR-010 all test tasks. SC-001..005 map to T006, T009, T012,
T015, T017/T002. 100%.
Constitution: no core change; tests offline over scripted adapters; no fallback or resend; mock results labelled. No conflict.
Metrics: 10 FR, 5 SC, 20 tasks, coverage 100%, ambiguity 0 open, duplication 0, critical 0.
