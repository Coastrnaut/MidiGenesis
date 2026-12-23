# Analysis: MG-1360 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| T1 | Terminology | LOW | spec Key Entities, plan, tasks | spec says "brief", plan/tasks use the report's prompt id | spec Key Entities now defines Brief = prompt id |
| U1 | Underspecification | LOW | data-model Pair row | "stop" not defined for a cell with repairs | defined as the last entry of `stop_reasons` |

Coverage: FR-001 T002/T005/T009; FR-002 T006/T007; FR-003 T012/T013; FR-004 T012/T013/T014; FR-005 T007/T008;
FR-006 T007/T010/T011; FR-007 T004/T010; FR-008 T010/T014 (mocks, P10 zero sends); FR-009 no build task (negative rule,
no metric row touched). SC-001 P1; SC-002 P2-P5; SC-003 T010; SC-004 P6; SC-005 T010; SC-006 T010/T014.

Constitution: no conflict (Qt-free core, offline, mocks never count, no metric rows). Requirements 9, tasks 16, coverage
100% of buildable FRs, ambiguities 0 open, duplications 0, critical 0.
