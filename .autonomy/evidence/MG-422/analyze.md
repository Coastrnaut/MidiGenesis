# /speckit-analyze MG-422 (2026-11-30)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| U1 | Underspecification | MEDIUM | spec FR-003 | "Last bar" of a group whose last note ends exactly on a bar line | Plan: last bar = bar of (latest end - 1 tick), so a group ending on a bar line duplicates into that next bar |
| U2 | Underspecification | MEDIUM | spec FR-007 | Selecting new notes must not pick up notes created concurrently elsewhere | Plan: new IDs limited to the mapped target tracks; the edit path is single-threaded on the UI thread |
| I1 | Inconsistency | LOW | spec US2 vs research | "insert marker / playhead" in sources vs pointer bar here | Research records the deviation (no roll playhead yet) |
| C1 | Coverage | LOW | SC-004 | Lock-at-apply covered in T010 only | Accepted: validateEdit is the single apply-time authority, already covered by MG-420 tests |

Coverage: FR-001 T002,T005; FR-002 T008,T009; FR-003 T006,T007; FR-004 T004,T006; FR-005 T010,T011; FR-006 T010; FR-007 T012,T013; FR-008 T012,T013; NFR-001..003 T001,T015. SC-001..SC-004 T006,T010.

Metrics: 11 requirements (8 FR + 3 NFR), 16 tasks, coverage 100%, 0 open ambiguities, 0 duplications, 0 critical, 0 high. Constitution: aligned. Proceed.
