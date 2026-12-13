# Analysis: Leave muted tracks out of the exported song file

Read-only check of spec, plan and tasks on 2026-12-12.

| Requirement | Tasks |
|---|---|
| FR-001 | T003, T005 |
| FR-002 | T003, T005, T006, T007 |
| FR-003 | T003, T004 |
| FR-004 | T003, T004, T005 |
| FR-005 | T003, T005 |
| FR-006 | T004, T005 |
| FR-007 | T006, T008, T009 |
| FR-008 | T003 |

| Finding | Severity | Result |
|---|---|---|
| The existing unit test expects that the song file keeps every track with the option | medium | That is the behaviour the acceptance text replaces; T004 changes the number and names the reason. No other check is loosened. |
| The independent reader finds a track by its place in the project | medium | T007 adds the place rule of the data model; otherwise a correct export would be reported as wrong. |

Coverage 8 of 8 requirements. No constitution conflict. No open critical finding.
