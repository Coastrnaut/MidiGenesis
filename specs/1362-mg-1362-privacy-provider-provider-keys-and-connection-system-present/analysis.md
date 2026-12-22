# Analysis: MG-1362 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| U1 | Underspecification | MEDIUM | tasks T010 | the no-model text of the new row was vague ("hidden text ...") | T010: empty row with no model, as the other value rows (slot `noModelYet`) |
| C1 | Coverage | LOW | FR-010 | no task said the records keep their fields | T009 states `describeParameters`/`derivedToJson` unchanged; T008 runs the existing tests |
| I1 | Inconsistency | LOW | data-model vs T003 | data-model keeps only deprecated/retired; T003 did not say active maps to empty | T003 now says lifecycle "active" -> empty |

Coverage: FR-001 T009/T011; FR-002 T009/T011 (R2); FR-003 T002/T003/T006; FR-004 T005/T012; FR-005 T004/T006/T012;
FR-006 T005/T012 (R8); FR-007 T003/T006 (R4); FR-008 T010 (reads saved metadata); FR-009 T006/T011/T012; FR-010 T009/T008;
FR-011 T009/T010. SC-001 T011; SC-002 T012; SC-003 T012; SC-004 T006; SC-005 all tests.

Constitution: Qt-free core (T002-T004 in mg_core), offline and no provider calls (scripted MOCK port), replay of old
snapshots (R4), GUI split MG-1362-gui, no metric registry rows. No conflict.
Requirements 11 FR + 5 SC, tasks 15, coverage 100%, critical 0.
