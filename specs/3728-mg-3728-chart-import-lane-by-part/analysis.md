# Analysis: MG-3728 (spec, plan, tasks)

| ID | Category | Severity | Location | Summary | Action |
|----|----------|----------|----------|---------|--------|
| C1 | Coverage | LOW | FR-010, FR-012 | Per-channel self-check and reruns have no new task; the existing MG-3714 cases (roundTrip reruns) cover them | T012 runs them; no change |
| F1 | Consistency | LOW | spec US2 vs research R2 | Program 56 -> TPT, 33 -> BASS, drum 38 -> SNARE agree with the table and the funk drum map | none |
| U1 | Underspecification | LOW | FR-006 | Only lane_by_order is printed on stderr; lane_by_program is report-only (contract says so) | none |

Coverage: FR-001 T002; FR-002 T002; FR-003 T004; FR-004 T004, T007, T009; FR-005 T003; FR-006 T007, T009, T010;
FR-007 T009; FR-008 T002; FR-009 T003; FR-010 T012; FR-011 T007; FR-012 T012. SC-001 T005; SC-002 T008; SC-003 T011;
SC-004 T006, T012; SC-005 T012.

Constitution: no conflict (Qt-free core, deterministic, planted fixtures, no network).

Metrics: 12 FR, 5 SC, 13 tasks, coverage 100%, 0 ambiguities, 0 duplicates, 0 critical.
