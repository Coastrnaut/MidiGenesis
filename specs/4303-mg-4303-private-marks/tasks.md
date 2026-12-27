# Tasks: Real private marks (MG-4303)

**Input**: Design documents from `specs/4303-mg-4303-private-marks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: required (FR-035). In each phase the tests are written first and must fail before the code is written.

> The owner said yes on 2026-12-23. Stage 1 is built now: phase 2 here and the folders of MG-4338 to MG-4342. Phases 8 to 10 (stage 2) aren't built.

**Organization**: this folder holds the tasks of MG-4303 itself and, for later, those of stage 2. The tasks of MG-4338 to MG-4342 are in their own folders. The
story label shows which user story a task serves. A test and its planted fault are named in [contracts/route-tests.md](contracts/route-tests.md); "PF" means: apply the patch
`planted-4303-*.patch` in a working copy, build, run, save the log, name log and line here, take the patch back.

## Phase 1: Setup

- [X] T001 Write the owner's answers to O1 and O3 of 2026-12-23 into `specs/4303-mg-4303-private-marks/spec.md` (Clarifications); the others follow the recommendation (reader tick00, 2026-12-24: spec.md:48, :63, :65)
- [X] T002 The lead allocates MG-4303 and MG-4338 to MG-4342 in `.autonomy/ledger.json`, sets the needs of the plan's table, and binds the six folders with `mg_ledger bind` (reader tick00, 2026-12-24: .autonomy/ledger.json:231827, :232784, :232813, :232842, :232874, :232904)
- [ ] T003 An independent reader judges the checklists of the six folders; open points are fixed before the gate
- [X] T004 [P] Create `tests/private_marks.cmake`, include it from `tests/CMakeLists.txt`, with one label `private` and test names `private.*` (reader tick00, 2026-12-24: tests/CMakeLists.txt:279, tests/private_marks.cmake:6)
- [ ] T005 [P] Build the canary song and its twin in `tests/core_standalone/private_canary.h` (contracts/route-tests.md); original music only

## Phase 2: Foundation, id A (MG-4303): marks in the song

**Goal**: a song holds marks, nothing loses them, unreadable means private. Serves stories 1, 3 and 6. No window or command shows it yet.

**Independent test**: `ctest -R "^private\.marks\."`

- [X] T006 [P] [US3] Test `private.marks.life` (13 steps of AC-7) in `tests/core_standalone/private_marks_check.cpp`, case `life`; PF: merge takes only one side's marks (reader tick00, 2026-12-24: private.marks.life Passed, gate 2)
- [X] T007 [P] [US3] Test `private.marks.damage` (at least 20 damaged forms, version 2 without a list, a list in version 1, unknown kind, more than 256 marks) in `tests/core_standalone/private_marks_check.cpp`, case `damage`; PF: an unknown kind is skipped (reader tick00, 2026-12-24: private.marks.damage Passed, gate 2)
- [X] T008 [P] [US6] Test `private.marks.old` (old songs, old program) in `tests/core_standalone/private_marks_check.cpp`, case `old`; PF: version 2 for all songs; PF: version 1 with marks (reader tick00, 2026-12-24: private.marks.old Passed, gate 2)
- [X] T009 [P] [US3] Test `private.marks.history` in `tests/core_standalone/private_marks_check.cpp`, case `history`; PF: only the version's own marks count (reader tick00, 2026-12-24: private.marks.history Passed, gate 2)
- [X] T010 [P] [US1] Test `private.marks.actors` (role, assistant, merge, automatic run) in `tests/core_standalone/private_marks_check.cpp`, case `actors`; PF: the commit path doesn't compare (reader tick00, 2026-12-24: private.marks.actors Passed, gate 2)
- [X] T011 [P] [US3] Test `private.marks.rebuild` in `tests/core_standalone/private_marks_check.cpp`, case `rebuild`; PF: a lost mark is dropped without a word (reader tick00, 2026-12-24: private.marks.rebuild Passed, gate 2)
- [X] T012 Write `include/midigenesis/core/private_marks.h` and `src/core/private_marks.cpp`: read, check ("At most 256 marks", kinds `song`, `track`, `section`, `bars`, start before end), set, state (`none`, `some`, `whole`, `unreadable`, `unsettled`), cover, join, fingerprint, and the text of the fixed line for plan and chart text (used by C and D); add to `src/CMakeLists.txt` (reader tick00, 2026-12-24: include/midigenesis/core/private_marks.h:19, src/core/private_marks.cpp:142-157, :174; private.marks.damage Passed)
- [X] T013 Write and read document version 2 only for songs with marks in `src/core/score.cpp`, `include/midigenesis/core/score.h` and `src/core/project.cpp` (reader tick00, 2026-12-24: src/core/score.cpp:94, :295; private.marks.old Passed)
- [X] T014 [US3] Compare marks at every commit, join them at undo, redo and restore, refuse a lost mark from anyone but a person, and set, settle or remove a mark in one step (contracts/private-marks.md, research D5) in `src/workspace/service.cpp` and `src/workspace/revision_restore.cpp` (reader tick00, 2026-12-24: src/workspace/service.cpp:381-386; private.marks.actors, private.marks.life Passed)
- [X] T015 [US3] Join marks of both sides and name them in the report in `src/workspace/selective_merge.cpp`, `src/workspace/merge_action.cpp`, `src/workspace/candidate_promotion.cpp` (reader tick00, 2026-12-24: src/workspace/selective_merge.cpp:935; private.marks.life, private.marks.history Passed)
- [X] T016 [US3] Keep marks or set `unsettled` after a rebuild in `src/mgl/compiler.cpp`, `src/workspace/chart_refresh.cpp`, `src/workspace/chart_project.cpp`, `src/workspace/midi_reimport.cpp` (reader tick00, 2026-12-24: src/mgl/compiler.cpp:1492, src/core/private_marks_follow.cpp:149; private.marks.rebuild Passed)
- [ ] T017 [US3] The same rules for a song without a workspace (undo, redo, save, recovery) in `src/gui/document.cpp`; candidate records in `src/generators/candidate_record.cpp`
- [X] T018 [US3] Present marks of all branch heads, removed marks, and present marks joined into new branches and promotions (research D5) in `src/workspace/service.cpp`, with a function other parts can call (reader tick00, 2026-12-24: src/workspace/private_present.cpp:85, :135; private.marks.history Passed)
- [ ] T019 Run the tests of T006 to T011 and the existing tests for locks, merge, restore, archive and song files; run the PFs; write logs and lines here

**Checkpoint**: marks can't be lost. Nobody can set one yet outside tests.

## Phases 3 to 7: MG-4338 to MG-4342

| Part | Tasks |
|---|---|
| B, every AI route refuses | [MG-4338](../4338-mg-4338-private-gate/tasks.md) |
| C, the MCP servers refuse | [MG-4339](../4339-mg-4339-private-mcp/tasks.md) |
| D, edits and exports | [MG-4340](../4340-mg-4340-private-edits/tasks.md) |
| E, window and command line | [MG-4341](../4341-mg-4341-private-window-cli/tasks.md) |
| F, public texts | [MG-4342](../4342-mg-4342-private-texts/tasks.md) |

The numbers T020 to T060 were theirs in the first version of this list and aren't used again.

## Phase 8: id G: leave out in verbs and Regenerate

**Goal**: Ask, Regenerate, Vary and Revise work beside private parts. Serves stories 1 and 2. Needs F and MG-4315.

**Independent test**: `ctest -R "^private\.(clean|route\.r[1-6]_)"`

- [ ] T061 [P] [US1] Test `private.clean` in `tests/core_standalone/private_clean_check.cpp`: research D10 item by item, twin song gives the same bytes, no gap in numbers; PF: a metadata key outside the allowed list stays
- [ ] T062 [US1] Write `include/midigenesis/ai/cleaned_song.h` and `src/ai/consent/cleaned_song.cpp`; call it where `ai::songForProvider` is called
- [ ] T063 [US1] Ask from the cleaned copy as notes, with the sentence for the AI and the fingerprint of the copy, in `src/ai/verbs.cpp`; Section edit and Global change stay refused
- [ ] T064 [US2] Neighbours, locks and chords for Regenerate, Vary, Revise in `src/orchestration/region_instructions.cpp` and `src/orchestration/contextual_actions.cpp`; answers can't touch a marked part
- [ ] T065 [US2] The line names what is left out in `src/gui/private_line.cpp`; a critique from before the mark is left out in `src/gui/ai_verb_panel.cpp`
- [ ] T066 Change the expected end state of R1, R2 and R6 in the tests of phase 3; run tests and PFs; logs and lines here

## Phase 9: id H: leave out for roles and critique

- [ ] T067 [US4] First texts and findings from the cleaned copy in `src/orchestration/roles/role.cpp`, `src/orchestration/roles/role_context.cpp`, `src/orchestration/independent_critic.cpp`
- [ ] T068 [US4] All song tools from the cleaned copy in `src/orchestration/song_tools.cpp` (`runSongTool`, draft check, proposals); plan and chart tools not offered in `src/orchestration/roles/role_tools.cpp` and `src/mcp/tools/role_tools.cpp`
- [ ] T069 [US4] Repairs, lock refusals and checker's messages to an AI from the cleaned copy in `src/orchestration/coordinator.cpp` and `src/orchestration/lock_check.cpp`; the person sees the full text
- [ ] T070 [US4] Change the expected end state of R7 and R8 in the tests of phase 3; run tests and PFs; logs and lines here

## Phase 10: id I: leave out over MCP

- [ ] T071 [US4] Answers from the cleaned copy through `Target::shown()` in `src/mcp/tools/tool_support.h` and in every tool that reads the project directly (`inspection_tools.cpp`, `edit_tools.cpp`, `evaluation_tools.cpp`, `evolution_tools.cpp`, `melody_tools.cpp`)
- [ ] T072 [US4] Neutral version handles, history without reason and scope, and refusal of whole score, chart, plan, exports and whole-song proposals in `src/mcp/tools/song_workspace_tools.cpp`, `mgl_tools.cpp`, `export_tools.cpp`
- [ ] T073 [US4] The same sentence for each attempt on a marked place, in merge and promotion too, in `src/mcp/tools/song_workspace_tools.cpp`
- [ ] T074 [US4] Change the expected end state of R12; twin songs give the same answers of all tools; run tests and PFs; logs and lines here

## Phase 11: Closing

- [X] T075 [P] Test `private.speed` in `tests/core_standalone/private_speed_check.cpp` with 10,000 notes; report the number (SC-009), no pass or fail on a loaded machine (reader tick00, 2026-12-24: private.speed Passed, gate 2; written in tests/gui/test_private_routes.cpp:675-682, registered tests/private_marks.cmake:94)
- [ ] T076 Public pages, settings text and line texts for the end state of stage 2, in the files of T057 and T058
- [ ] T077 Converge with a table: each FR, SC and AC with file and line or test, or the gap, in the report of the id
- [ ] T078 An independent reader goes the person's way of `specs/4303-mg-4303-private-marks/quickstart.md` on a fresh build

## Phase 12: Convergence

- [ ] T079 Print the line about private parts before a send on the command line for songs without marks too, or change FR-025 to what stage 1 does, per FR-025 (partial)

## Dependencies

- T004 and T005 before the first test. MG-4303 before all; MG-4338, MG-4339 and MG-4340 in any order after it; then MG-4341; then MG-4342.
- G after F, H and I after G; H and I at the same time (both touch `src/mcp/tools/role_tools.cpp` only in H).
- From outside, for stage 2 only: MG-4314, MG-4323 and MG-4315 before G; MG-4322 before I.

## Parallel examples

- Phase 2: T006 to T011 are six files of their own.
- After MG-4303: MG-4338, MG-4339 and MG-4340.

## Implementation strategy

1. **Smallest useful step**: A to F. The promise is true, at the price that AI features refuse a song with a mark.
2. Then G, because Ask and Regenerate are what a person uses most beside a private part.
3. Then H and I.
4. MG-4303 and MG-4338 to MG-4342 are gated as one batch. Stage 1 isn't shown to people in parts (FR-037).

## Coverage (analyze, 2026-12-23)

Every FR, SC and AC with the tasks and tests that will meet it. Nothing is built, so this shows only that nothing is forgotten.

| Item | Tasks | Test |
|---|---|---|
| FR-001, FR-002, AC-1, SC-007 | T012, MG-4341 | `private.window.marks`, `private.cli.person`, `private.window.line` |
| FR-003, AC-3 | T014, MG-4341 | `private.marks.actors`, `private.marks.history`, `private.window.marks`, `private.cli.person` |
| FR-004, FR-034 | MG-4341, MG-4342 | `private.window.marks`, `private.docs` |
| FR-005 to FR-009, SC-008 | T012, T062 | stage 1: all route tests (refused); stage 2: `private.clean` and the twin song |
| FR-010, AC-7, SC-003 | T013, T014, T015, T016, T017 | `private.marks.life` |
| FR-011, FR-012 | T014, T015, T017 | `private.marks.life` |
| FR-013, AC-8 | T018 | `private.marks.history` |
| FR-014, AC-18 | MG-4340 | `private.marks.edits` |
| FR-015, AC-19 | T016 | `private.marks.rebuild` |
| FR-016, AC-20 | MG-4340, MG-4339 | `private.export.text`, `private.route.r12_files` |
| FR-017, AC-9, SC-005 | T012, T013 | `private.marks.damage`; "unreadable" song in every route test |
| FR-018, AC-16, SC-004 | T013, MG-4338 | `private.marks.old`; "no marks" song in every route test |
| FR-019, AC-17 | T013 | `private.marks.old_program` |
| FR-020, FR-021, FR-035, AC-2, AC-5, SC-001, SC-002 | MG-4338, MG-4339 | all `private.route.*` |
| SC-006 | MG-4338 | `private.route.unknown` |
| FR-022, AC-13 | MG-4338 | `private.gate.saved`, `private.gate.retry` |
| FR-023 | MG-4338 | `private.gate.no_fallback` |
| FR-024, AC-14 | MG-4338 | `private.gate.running` |
| FR-025, AC-4 | MG-4341, T065 | `private.window.line`; stage 2 needs MG-4323 |
| FR-026, AC-21 | stage 2, with G | `private.window.own_words` |
| FR-027, AC-6 | MG-4340, T064, T069 | `private.answer`, `private.route.r7_roles_text` |
| FR-028, AC-22 | MG-4338, T065 | `private.route.r1_ask`, `private.route.r8_critique` |
| FR-029 | stage 1: the record names the refusal, MG-4338, MG-4339; counts with G | point 4 of every route test |
| FR-030, AC-15 | MG-4341 | `private.window.sent_before` |
| FR-031, FR-032, AC-10, AC-11 | MG-4339, T071, T072, T073 | `private.route.r12_song`, `private.route.r7_role_tools` |
| FR-033, AC-12 | MG-4339 | `private.route.r12_files` |
| FR-036, FR-037 | MG-4342, MG-4341 | `private.docs`; the order of the ids |
| SC-009 | T075 | `private.speed` (reported) |

Not proven by any test, on purpose: an assistant that reads the song file itself (FR-034), and requests of a real provider (all tests use stand-ins).
