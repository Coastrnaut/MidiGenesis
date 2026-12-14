# Analysis: Section clips by command and in the window

Check of spec, plan and tasks with `speckit-analyze` on 2026-12-13, before any code.

| Requirement | Tasks | Test of each half |
|---|---|---|
| FR-001 | T002, T004, T010 | T001 (texts), T003 (`midi-export`), T009 (`studio export`) |
| FR-002 | T002 | T001 (order), T003 (files) |
| FR-003 | T002 | T001 (numbers), T001 and T003 (numbers in a list) |
| FR-004 | T002 | T001 (each refusal, names in the message), T003 (exit, no file, preview), T009 (dry run) |
| FR-005 | T004, T010 | T003 (empty), T009 (other format) |
| FR-006 | T002, T004 | T003 |
| FR-007 | T004 | T003 (with and without the option) |
| FR-008 | T008 | T006 (default, remembered, letter, spoken name, not available) |
| FR-009 | T007 | T005 (listed equals written, clips alone), T006 (the box changes the list) |
| FR-010 | T007, T010 | T005 (window part against the export), T009 (both commands) |
| FR-011 | T002, T004, T007 | T003, T005 (without clips no clip file and no new word); the older tests of the export compare the bytes |
| FR-012 | T002 | T003 (song file), the older tests of the dialog (song in the window) |

| Finding | Severity | Result |
|---|---|---|
| The plan did not name the Qt-free check of the guided export, which T005 extends. | low | Added to the plan. |
| "The first section with that name" in the contract and "that section keeps its name" in the spec could be read against each other for `chorus`, `chorus`, `chorus 2`. | low | Both hold: the names are `chorus`, `chorus 3`, `chorus 2`. T001 tests exactly this case. |

12 of 12 requirements have a task and a test. 15 tasks, none without a requirement except the documents, rows and builds of the last phase. No conflict with the
constitution. No open finding.
