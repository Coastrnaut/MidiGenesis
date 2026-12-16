# Analysis: What a song keeps through export and import

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T013 |
| FR-002 | T003, T004 |
| FR-003 | T003 |
| FR-004 | T001, T002 |
| FR-005 | T005, T007 |
| FR-006 | T006, T008 |
| FR-007 | T001, T003, T005 |

| Finding | Severity | Result |
|---|---|---|
| A plain export of a track with a bank select and a program change at the same later time writes the program first. | high | Known and open: it cannot be changed without changing existing bytes. FR-002 asks for the order in exports with an articulation map only. Reported for a decision. |
| SC-001 promised every role, but a format 0 file joins the parts of one channel; with two roles none can be kept. | medium | The spec now says so. |
| No test had more parts than channels, the usual case for a layered song. | medium | Added (T013). |
| The version id in a report differs in every run when the song comes from a file. | low | The contract now says that the token is what to compare. |

Tried by hand on 2026-12-13 with the built command line: a song of 20 parts on 9 channels, exported with and without marks and read again. With marks 20 of 20 roles came back, without them 2. From the format 0 file 9 parts
came back, one per channel. `studio export --export-report` wrote the report for mid, musicxml and package with the same version token, and refused production. The tests were not run.

Coverage 7 of 7 requirements. No constitution conflict. One finding is open and waits for a decision.

A finding that came in later, and its correction: [amendments/001.md](amendments/001.md).

Which test covers which half of a requirement: [amendments/002.md](amendments/002.md).
