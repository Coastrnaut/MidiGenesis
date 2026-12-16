# Analysis: MG-3558 (2026-12-13)

Spec, plan and tasks read against each other and against the constitution, before any code.

| ID | Severity | Where | Finding | Done |
|---|---|---|---|---|
| F1 | Medium | spec FR-001, plan 6 | `evolve.search` stores through `createCandidate`, so a check only there would end a whole search at its last step | Plan 6 and T009 check each individual |
| F2 | Low | spec FR-003 | The counts that `beat-feel` prints today (delayed, moved) include notes that then go back | The new line says how many stayed; the old counts keep their meaning "would move" |
| F3 | Low | plan 5 | A base whose locked bars hold controller events can never be compiled again, since a plan writes none | Right: the compiler cannot keep them, so it refuses; the text names the section |

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T004..T009, T012 |
| FR-002 | T002, T003, T010 |
| FR-003 | T012, T013 |
| FR-004 | T004, T010 |
| FR-005 | T005, T008, T010, T011 |
| FR-006 | T005, T010, T011 |
| FR-007 | T006, T007, T010 |
| FR-008 | T002, T003 |
| FR-009 | T003, T014, T018 |
| FR-010 | T015 |
| SC-001..SC-003 | T010, T011, T013; T018; T003 |

Constitution: no conflict. Requirements 10, tasks 18, every requirement has a task, no critical finding.

## After the code (2026-12-13)

- The lead asked whether tempo, metre and key can change in locked bars. The key can, through `mgl compile --base`. FR-008, the contract and T019 were added and the check was extended.
- T018 by hand: ten songs from docs/lab (four of `ep-pilot`, six of `songs`), seven commands each: `mgl compile`, `compile --base`, `beat-feel` to a project and to MIDI, `pipeline`, `mgl patch` and its dry run. Program before the feature against program after: all files and all printed lines equal, 10 of 10.
- By hand with locks: a section of 16 bars and a region lock of two bars. `compile --base` with another seed and with another key, `pipeline`, `mgl patch` and its dry run each end with exit code 5, name track, bars and lock, and leave no file; the program before wrote its files in all of these cases. The same plan and seed again passes. `beat-feel` keeps the notes in the locked bars.
- Not tried by hand: the MCP tools, and everything in the test programs; those wait for the one full test run.
- Tests whose expectation changes: none found, also not for tempo, metre and key. The MCP cases that compile over a locked song use the same key as the song.

## Converge (2026-12-13)

Three small gaps, closed as T020 to T022: `evolve.refine` used the narrower rule, `mgl.compile_candidate` on a session song had no test for a section or region lock, and a long refusal lost its advice when an MCP answer is cut. Ten songs compared again afterwards: 10 of 10 equal. No further gap found by reading. No test has been run.
