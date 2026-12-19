# Analysis: one rule for a repeated option

Read-only check of spec, plan and tasks on 2026-12-18.

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T004, T005, T006 |
| FR-002 | T002, T003, T006 |
| FR-003 | T002, T003, T006 |
| FR-004 | T003, T004 |
| FR-005 | T007, T008, T009 |
| FR-006 | T002, T003 |
| FR-007 | T010 |

| Finding | Severity | Result |
|---|---|---|
| SC-003 (nothing written) had no explicit test step | low | T003 now checks that the `--out` file is absent. |
| FR-006 (`--help` twice) had no test step | low | Added to T003. |
| The front-door check reads `--name` words without knowing which words are values | medium | Accepted (research.md): those parsers already refuse or misread a value that starts with two dashes. |

Coverage 7 of 7 requirements. No constitution conflict (Qt-free header, no network, values never printed). No open
critical finding.
