# Analysis: Exact values, a way back, and a snap switch

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T005 |
| FR-002 | T005 |
| FR-003 | T001, T002 |
| FR-004 | T003, T004, T014 |
| FR-005 | T005, T006, T012 |
| FR-006 | T003 |
| FR-007 | T005, T007, T012 |

| Finding | Severity | Result |
|---|---|---|
| A zoom step made while drum rows were folded and taken back after unfolding showed the highest keys, because the folded place was used for all rows. | high | Corrected (T014). |
| The spec kept the steps until the window closes; the program forgets them when another song is opened, which is right. | medium | Clarification corrected. |
| It was not said whether "Move notes to the grid" obeys the snap switch. | medium | Clarification and test added (T012). |
| The velocity command without a selection, with nothing to change, and on several tracks was not in the spec. | low | Edge cases added. |

The window was not tried by hand, because no window may be opened on this machine tonight; code and tests were read. The tests were not run.

Coverage 7 of 7 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
