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
