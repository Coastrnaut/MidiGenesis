# Analysis: What a MusicXML score lost

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T003, T008 |
| FR-002 | T001, T002, T008 |
| FR-003 | T001, T003, T008 |

| Finding | Severity | Result |
|---|---|---|
| No test looked at the command itself, only at the comparison behind it. | medium | Added (T008). |
| A song with thousands of losses filled the screen; the first hand trial showed it. | medium | The text shows five of each kind and part since 11c58f443. Spec and contract now say so. |
| FR-001 asked for a bar with every loss; velocities, articulations and controllers are counted per part. | medium | The requirement now says which have a bar. |
| F1 had no formula, and what is not compared was not said. | low | Both added. |

Tried by hand on 2026-12-13 with the built command line: a song with one planted loss of each of five kinds (a shortened overlap, a moved start, another length, a velocity, a fractional tempo). All five were listed, nothing
was written and the song kept its hash. A song without notes gave F1 1. The tests were not run.

Coverage 3 of 3 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
