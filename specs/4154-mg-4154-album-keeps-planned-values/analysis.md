# Analysis: MG-4154 (spec, plan, tasks)

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| U1 | Underspecification | MEDIUM | tasks.md T007 | Where the song revision comes from was not said; the album revision is written in the same transaction as the song version | Fixed: T007 names the RevisionId passed to `alsoInTransaction` (src/workspace/album_store.cpp:226) and sets `song` there |
| A1 | Ambiguity | MEDIUM | tasks.md T013 | "record bytes equal those built without the change" had no reference to compare with | Fixed: compare with the record text the test builds from the same album |
| I1 | Inconsistency | LOW | ledger AC-1 vs spec SC-001 | The ledger says "research's 12 planted cases"; the fixture (MG-3824 cases.json) holds 14 | Kept 14: all cases go through add-track, a superset of the ledger's wording |
| C1 | Coverage | LOW | spec Assumptions | ws_cli album add and the studio album panel call the same store function and get no test of their own | Accepted: the fault and the fix are in the store; the user-path test goes through `studio album add-track` |

## Coverage

| Requirement | Tasks | Test |
|-------------|-------|------|
| FR-001 | T002, T003, T007 | cases |
| FR-002 | T007 | cases (new slot covered by old/together albums built with add-track on unplanned ids) |
| FR-003 | T005, T008 | cases |
| FR-004 | T003, T005, T009 | old_album |
| FR-005 | T010 | help |
| FR-006 | T012 | together |
| FR-007 | T006, T009, T011, T013 | all four |
| FR-008 | T014 | all (offline, synthetic) |
| SC-001..003 | T006, T009, T011, T013 | all four |

Constitution: no conflict (Qt-free core kept, offline, no MGL change). Metrics: 8 FR, 3 SC, 15 tasks, coverage 100%,
ambiguities 1 (fixed), duplications 0, critical 0.
