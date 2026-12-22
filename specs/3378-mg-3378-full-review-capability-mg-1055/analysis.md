# Specification Analysis Report: MG-3378

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| I1 | Inconsistency | MEDIUM | spec US1 Independent Test vs tasks T006/D2 | Spec fixture says a 16-beat song; tasks use 8 bars of 4/4 (32 beats) with the section ending after the last note | Spec US1 test now uses the T006 fixture (32 beats, section after the last note) |
| U1 | Underspecification | MEDIUM | spec Edge Cases vs tasks T005 | The text clause must keep the existing sentence prefix (two existing assertions read it) | FR-003 states the clause is appended after the existing sentence |
| C1 | Coverage | LOW | FR-006, FR-007 | Constraints with no build task | Recorded as intentionally task-free |

Coverage: FR-001 T001/T002/T004/T006; FR-002 T003/T004/T006; FR-003 T004/T005/T006 (D3); FR-004 T007/T008; FR-005 T002
(shares unchanged)/T008 (golden); FR-008 T006/T008/T009. SC-001 T006; SC-002 T006/T008; SC-003 T005/T009 regex.

Constitution: mg_core Qt-free (src/analysis, src/shell), offline, read-only, explicit fixture change, no registry rows.
Metrics: 8 FR, 3 SC, 9 tasks, 100% coverage of buildable requirements, 0 critical/high, 2 medium, 1 low; all addressed.
