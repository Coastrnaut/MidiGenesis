# Analysis: See a crescendo before it is applied

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T003 |
| FR-002 | T001, T002 |
| FR-003 | T001, T003 |
| FR-004 | T001, T003 |

| Finding | Severity | Result |
|---|---|---|
| With nothing selected, E and R said that the selection is already a straight ramp. | medium | Corrected (T008, T009). |
| The spec did not say that a drawn ramp is applied on release, while one shown by key waits for Enter. | medium | Clarification added. |
| Notes on several tracks need a second confirmation in the roll; the spec was silent. | low | Edge case added. |
| The held ramp is the very edit that is sent on Enter, so shown and applied values cannot differ. | none | No change. |

The window was not tried by hand, because no window may be opened on this machine tonight; code and tests were read. The tests were not run.

Coverage 4 of 4 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
