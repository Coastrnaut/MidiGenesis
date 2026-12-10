# Analyze: MG-1027 (/speckit-analyze, 2026-12-09)

Inputs: spec.md (FR-001..009, SC-001..005, 2 stories, 5 clarifications), plan.md, tasks.md (T001..T013), constitution.

| ID | Category | Severity | Location | Finding | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | MEDIUM | spec FR-005 vs tasks T008 | Tasks gave the JSON part of a non-exited run a `proc.<kind>` code; the spec did not say what it holds | Fixed: FR-005 names `proc.timeout`, `proc.output_cap`, `proc.start`; T008 aligned |
| I2 | Inconsistency | LOW | research R5 vs FR-007 | Poller 64 MiB limit vs "records unchanged" | Already fixed at checklist (FR-007 lists it as the second intended difference); re-checked |
| U1 | Underspecification | LOW | tasks T005 | Grandchild absence check is OS-specific inside a product-free test | Accepted: OS calls in tests are allowed (only product code is restricted); FR-009 concerns the child program |
| D1 | Dependency | MEDIUM | all tasks | WIN window: nothing before Sat Dec 12 23:59 EST | Accepted: start rule in tasks.md; T001 records the time |
| C1 | Coverage | LOW | edge case "child closes streams but keeps running" | No dedicated test mode | Accepted: covered by `tree_sleep` (the child keeps its streams but the deadline governs); a stream-closing mode can be added at implement if cheap |

Constitution alignment: no conflicts (OS code in the seam files; Qt-free; no timing/memory claims).

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T004, T006, T007 |
| FR-002 | T005, T006, T007 |
| FR-003 | T005, T006, T007 |
| FR-004 | T005 |
| FR-005 | T005, T008 |
| FR-006 | T010, T013 |
| FR-007 | T009-T011 |
| FR-008 | T013 |
| FR-009 | T002 |
| SC-001 | T005 |
| SC-002 | T005 |
| SC-003 | T005, T006, T007 |
| SC-004 | T011 |
| SC-005 | T013 |

Metrics: 14 requirements, 13 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

Next: implement only after Sat Dec 12 23:59 EST and the lead's go.
