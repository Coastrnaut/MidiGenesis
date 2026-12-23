# Analysis: MG-2534 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| I1 | Inconsistency | MEDIUM | spec.md US1 scenario 3, tasks.md T005 | The spec plants a schema mismatch at entry 31; T005 planted an out-of-range pitch, which is a semantic issue, not a schema one | Fixed: T005 plants the pitch as a string |
| U1 | Underspecification | MEDIUM | spec.md FR-009, tasks.md T015 | Who records and sends the "ask again" request was not stated in the task | Fixed: T015 says the existing role request path records it before sending, with consent and outbound display; no new send path |
| U2 | Underspecification | LOW | tasks.md T002, T011, T015 | The mg_core source list file is named loosely | Kept: the implementer adds sources where service.cpp and result_ingestion.cpp are listed |

Coverage: FR-001 T011/T012; FR-002 T012; FR-003 T013/T014; FR-004 T002/T004; FR-005 T005/T006; FR-006 T008/T009/T010;
FR-007 T007/T010; FR-008 T015/T016; FR-009 T015/T016; FR-010 T017; FR-011 T003/T013/T016. SC-001..SC-006 map to the
same cases plus the regression names in the test regex. 11/11 FRs covered (100%), 20 tasks, 0 unmapped tasks.

Constitution: Qt-free core for all new units (the Qt redirect test is in tests/qt only); offline tests; no stored field;
no CLI/MCP name. 0 critical, 0 high. Ready for implement.
