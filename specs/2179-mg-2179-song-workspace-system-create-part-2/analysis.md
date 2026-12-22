# Specification Analysis Report: MG-2179

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Inconsistency | MEDIUM | tasks.md T010/T013, plan Testing | Planned a new `MG_WS_CLI` compile definition; the repo passes the CLI path as `MG_WS=$<TARGET_FILE:midigenesis_ws>` in the test ENVIRONMENT (tests/composer.cmake:143) | T010, T013 and plan use `MG_WS` |
| A2 | Underspecification | LOW | tasks.md T013 | Linking a core check to mg_studio_cli had no precedent named | names the adherence_baseline_check pattern (tests/adherence.cmake:73-74, mg_studio_cli + mg_mcp) |
| A4 | Brief rule | MEDIUM | plan.md Splits, tasks Strategy | GUI edits in src/gui were planned in this id; the standing rule makes GUI parts a split for the studio window slot | Splits names the GUI part (T005-T007, T010, T012, the alias) as a new id; this id keeps core and CLI |
| A3 | Underspecification | MEDIUM | spec FR-007, tasks T005 | attachImpl opens an existing song silently; a new-song call that reached a folder holding a song would "create" by opening it | FR-007 adds the backstop refusal; T005 refuses with `doc.new_song.exists` and creates nothing |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T003 |
| FR-002 | T003, T011 |
| FR-003 | T005-T009 |
| FR-004 | T007, T010 |
| FR-005 | T004 |
| FR-006 | T004, T011 |
| FR-007 | T005, T006-T008 (messages unchanged) |
| FR-008 | T010 (fixture chart, no provider) |
| FR-009 | T002 (default empty extra), T005 (generic attach unchanged) |
| FR-010 | T002, T003, T012 |
| SC-001 | T010 |
| SC-002 | T011 |
| SC-003 | T010, T011 |
| SC-004 | T011 |
| SC-005 | test regex (regression tests) |
| SC-006 | T009, T011, T014 |

Constitution: no conflict (Qt-free shared step in mg_core; one durable service; offline creation).
Unmapped tasks: T001, T015 (process). Metrics: 10 FR, 6 SC, 15 tasks, coverage 100%, 0 critical, 4 findings all fixed.
