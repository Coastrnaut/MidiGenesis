# Analysis: Get the last selection back

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T003, T008, T009 |
| FR-002 | T001 |
| FR-003 | T001, T003 |
| FR-004 | T001, T002, T009 |

| Finding | Severity | Result |
|---|---|---|
| A selection that was lost because another track was made active could not be taken back; the history saw only finished gestures. | high | Corrected (T008, T009). |
| The number of steps and how long they last were only in the code. | medium | Clarification added. |
| It was not said that an empty selection is skipped and that a skipped step does not come again. | low | Edge cases added. |

The window was not tried by hand, because no window may be opened on this machine tonight; code and tests were read. The tests were not run.

Coverage 4 of 4 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
