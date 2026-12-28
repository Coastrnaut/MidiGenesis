# Analysis: MG-5233

2026-12-27, before the code. Read: spec, plan, research, contract, tasks, constitution.

| ID | Category | Severity | Where | Finding | Done |
|---|---|---|---|---|---|
| E1 | Coverage | MEDIUM | SC-004, tasks T005 | No task looked for lock files left behind | T005 names the part "no file is left" |
| E2 | Coverage | LOW | FR-004, plan "Story 3" | "Another user's folder" can't be made without a second user, so no test covers it | Closed after the lead's reading (18:26): the test looks at folders of the administrator |
| E3 | Coverage | LOW | FR-002 on Linux | The path under `/tmp` isn't used on the Mac | T013, linux-ci |
| D1 | Constitution | none | principle I | Windows outputs stay byte-identical: only a comment in a shared header differs | T014 |

| Requirement | Tasks |
|---|---|
| FR-001, FR-002 | T003, T004 |
| FR-003, FR-004 | T007, T008 |
| FR-005, FR-006, FR-007 | T005, T006 |
| FR-008 | T003, T005 |
| FR-009 | T002, T011 |
| FR-010 | T014 |
| SC-001, SC-002 | T003, T011 |
| SC-003, SC-004 | T005 |
| SC-005 | T014 |
| SC-006 | T012 |
| SC-007 | T011 |

10 requirements, 14 tasks, every requirement has a task. Nothing critical is open.
