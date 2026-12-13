# Analysis: What a song keeps through export and import

Read-only check of spec, plan and tasks on 2026-12-12.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002 |
| FR-002 | T003, T004 |
| FR-003 | T003 |
| FR-004 | T001, T002 |
| FR-005 | T005, T007 |
| FR-006 | T006, T008 |
| FR-007 | T001, T003, T005 |

| Finding | Severity | Result |
|---|---|---|
| A plain export of a track with a bank select and a program change at the same later time writes the program first. | high | Out of reach without changing bytes; reported to the lead for a decision. |

Coverage 7 of 7 requirements. No constitution conflict. No open critical finding.
