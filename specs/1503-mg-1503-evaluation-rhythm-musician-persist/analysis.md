# Analysis: Only the drum rows in use

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T003 |
| FR-002 | T001, T002 |
| FR-003 | T001, T003 |
| FR-004 | T001, T003, T008, T009 |

| Finding | Severity | Result |
|---|---|---|
| When the window was closed while the rows were folded, the folded scroll position was stored. The next window showed all rows from the top, not the place from before. | high | Corrected (T008, T009). |
| FR-004 asked for the whole view as before; a horizontal zoom made while folded stays, which is what a person expects. | medium | The requirement now names the parts that return. |
| "Used" was defined by the active track; a hidden active track does not count. | low | The clarification now says so. |
| The plan says that every place turning a key into a height uses two functions. All uses in drawing, hit test, selection, guides, keyboard strip, zoom and audition were looked up; none computes it by itself. | none | No change. |

The window was not tried by hand, because no window may be opened on this machine tonight; code and tests were read. The side by side comparison has no fold and was looked at for that reason. The tests were not run.

Coverage 4 of 4 requirements. No constitution conflict. No open finding.

A finding that came in later, and its correction: [amendments/001.md](amendments/001.md).

Which test covers which half of a requirement: [amendments/002.md](amendments/002.md).
