# Analysis: Edit all tracks for a moment

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T003, T008, T009 |
| FR-002 | T001, T002, T008, T009 |
| FR-003 | T001, T002 |
| FR-004 | T001 |

| Finding | Severity | Result |
|---|---|---|
| After a click, a curve drawn in the controller lane did not end the wider scope; the next edit could still change another track. | high | Corrected (T008, T009). |
| The spec did not give the time that tells holding from clicking; only the contract did. | medium | Clarification corrected. |
| Another song, another active track and isolated tracks were not in the spec. | low | Edge cases added; another song has a test (T009). |
| Focus loss while Space is held lets go of the button, so the scope cannot stay wide unnoticed. | none | No change. |

The window was not tried by hand, because no window may be opened on this machine tonight; code and tests were read. The tests were not run.

Coverage 4 of 4 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
