# Analysis: MG-4384 (speckit-analyze, 2026-12-23)

Read-only pass over spec.md, plan.md and tasks.md against the constitution. No file was changed by the analysis itself.

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | spec FR-006, SC-004; T006 | The writer opens the database in WAL mode (src/workspace_qt/sqlite_store.cpp:2094), so `-wal`/`-shm` side files may appear or change; FR-006 counts "the database and its side files", the tests hash the database file only | FR-006 and SC-004 name the database file as byte-identical; side files and the lock as today |
| C1 | Coverage | MEDIUM | spec Edge Cases | No task tests `ws.health.integrity_unknown` or `ws.health.low_space` through MCP | Covered by the shared function and midigenesis_ws's own tests, or one more slot |
| I1 | Inconsistency | LOW | data-model.md, spec | "stopped -> ok when a later check passes" is only in the data model | One edge-case line in the spec |
| I2 | Inconsistency | LOW | FR-001, FR-005, T010 | FR-001 runs the check only with a grant; the no-grant edge case and T010 also run it read-only | FR-005 says song.info names it with or without a grant |
| C2 | Coverage | LOW | FR-008, T006 | No task names FR-008; T006's equality with midigenesis_ws covers it | Name FR-008 in T006 |
| C3 | Coverage | LOW | Edge "held by another session" | Unchanged behaviour, no new test | None |

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T004 |
| FR-002 | T003, T004, T006, T007 |
| FR-003 | T003, T013, T014 |
| FR-004 | T011 |
| FR-005 | T005, T009, T010, T011 |
| FR-006 | T004, T006, T007, T011 |
| FR-007 | T015 |
| FR-008 | T006 (implicit) |
| SC-001..SC-005 | T006, T007, T011, T008, T012, T014 |

Constitution: no conflict (mg_core links unchanged; offline; grants narrowed; planted faults as patches).
Metrics: 8 FR, 5 SC, 19 tasks, coverage 100%, ambiguities 0, duplicates 0, critical 0.
Next: fix U1, I1, I2 and C2 in the spec and tasks before implement (small text edits); C1 left to the reader.

Applied the same day (author): U1 (FR-006, SC-004 name the database file), I1 (edge case: a later passing check), I2 (FR-005 with or without a grant), C2 (T006 names FR-008). C1 open for the reader.
