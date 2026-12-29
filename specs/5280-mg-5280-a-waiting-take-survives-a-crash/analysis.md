# Analysis: spec, plan and tasks (MG-5280, 2026-12-28)

| ID | Kind | Severity | Where | Finding | State |
|---|---|---|---|---|---|
| D1 | Constitution VII | HIGH | spec D1, D2 | Unreviewed playing goes to the disk; who decides is not the writer | open: T001 |
| C1 | Conflict | HIGH | scope, FR-005 | The scope says "Keep removes the stored copy"; FR-005 waits until the song is safe on the disk | the lead agreed (12-28 15:22) |
| E1 | Coverage | MEDIUM | FR-003, FR-004, FR-013 | No task named the stored fields, the order of the questions or the rights of the folder | repaired: T003, T005 |
| E2 | Coverage | MEDIUM | SC-006 | No task ran the older tests on purpose | repaired: T021 |
| U1 | Gap | MEDIUM | data-model | The limit of 100,000 notes stood only there | repaired: Edge Cases |
| I1 | Path | LOW | plan, tasks | The review's file is `take_review_dialog` | repaired |
| U2 | Unknown | MEDIUM | Assumptions | What macOS does at the sign-out was not tried | open: T010 |
| R1 to R13 | Outside reading of 10c1047fc2 | HIGH to LOW | S1 to S13 | States, noted song, autosave, restored song, notes twice, lock, words, Undo, one at a time, list, held file, session end, unfinished files | repaired in the text: spec, data-model, plan, words, tasks |
| R14 to R16 | Outside reading of d55342153f | HIGH to LOW | S14 to S16 | A recovery file's name is used again; which data folder; the question at the session's end | repaired in the text: spec, data-model, plan, words, tasks, research |

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001, FR-010, FR-011 | T003 to T007 |
| FR-002, SC-005 | T004, T017 |
| FR-003, FR-013, FR-018, SC-004 | T003, T004 |
| FR-004 | T005, T007 |
| FR-005, FR-006, SC-002 | T011, T012 |
| FR-007 | T008, T009, T010 |
| FR-008, FR-009, SC-003 | T003, T004, T013, T014, T023 |
| FR-012 | T015, T016 |
| FR-014 | T019 |
| FR-015 | T020 |
| FR-016 | T024 |
| FR-017 | T018 |
| SC-001 | T005 |
| SC-006 | T002, T021 |

18 of 18 requirements and 6 of 6 criteria have a task. Tasks without a requirement: T001 and T022 (decisions, planted faults). D1 waits for the owner and U2 for the building. The lead agreed to C1 on 2026-12-28.
