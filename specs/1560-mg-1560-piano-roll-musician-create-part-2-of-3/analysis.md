# Analysis: Time range, swing inside it, and better new notes

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T013 |
| FR-002 | T001, T003 |
| FR-003 | T001, T002, T003 |
| FR-004 | T004, T005 |
| FR-005 | T006, T007 |
| FR-006 | T006, T008 |

| Finding | Severity | Result |
|---|---|---|
| FR-005 said "last edited", the clarification "length or place". A change of velocity does not count in the program. | medium | FR-005 corrected. |
| The step without the grid, the start and the end of the range were not written down; no test covered them. | medium | Clarifications and test added (T013). |
| A refused command without a selection was not in the spec. | low | Edge case added. |
| The moves are shown for the range that held when they were asked for. A later change of the range does not alter them. | low | Edge case added; shown and applied moves are the same list. |

The window was not tried by hand, because no window may be opened on this machine tonight; code and tests were read. The tests were not run.

Coverage 6 of 6 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
