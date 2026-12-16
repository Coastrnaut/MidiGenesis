# Analysis: See the articulation events before the export

Read-only check of spec, plan and tasks on 2026-12-12.

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T003 |
| FR-002 | T002, T003 |
| FR-003 | T002, T003 |
| FR-004 | T002, T004 |
| FR-005 | T002, T004 |
| FR-006 | T002, T004 |
| FR-007 | T002 |

| Finding | Severity | Result |
|---|---|---|
| The preview and the export could differ if the same event were computed twice | medium | It is recorded where it is made (T003); the test compares with the written file. |

Coverage 7 of 7 requirements. No constitution conflict. No open critical finding.

The documents were first written by script in one pass, and checked again on 2026-12-13; the result is in [amendments/001.md](amendments/001.md).

The test for each half of a requirement is listed in [amendments/002.md](amendments/002.md).
