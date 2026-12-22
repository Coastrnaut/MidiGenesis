# Analysis: MG-2719 (2026-12-22)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| C1 | Coverage | MEDIUM | FR-007, T007 | No test plants a locked note in the shaped bar | ac02 also regenerates with a locked note in the fill bar and requires it unchanged |
| F1 | Inconsistency | LOW | data-model vs spec | "formBoundary" holds the reason text | names aligned (reason = formBoundary) |

Coverage: FR-001 T003/T005, FR-002 T004/T005, FR-003 T006/T007, FR-004 T004/T007, FR-005 T002/T008/T009,
FR-006 T005, FR-007 T006/T007; SC-001 T010, SC-002 T005/T010, SC-003 T011. 7/7 FR, 3/3 SC, 11 tasks, 0 critical,
0 high, 0 ambiguity, 0 duplication. Constitution: Qt-free, determinism, locks, held-out: no conflicts.
