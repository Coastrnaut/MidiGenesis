# Tasks: Preview a fix before it is applied, and name what a repair must keep (MG-2708)

**Input**: design documents in `specs/2708-mg-2708-extends-mg-750-machine-applicable-fixes-for-the-most-frequen/`

## Phase 1: Setup

- [ ] T001 Register the new core files in src/CMakeLists.txt and the nine tests in tests/mgl/CMakeLists.txt, tests/cli/CMakeLists.txt and tests/gui/CMakeLists.txt; add the rows of tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: User Story 1 - See what a fix does before applying it (P1)

**Goal**: one report for command and editor. **Independent test**: `mgl.fix_preview`, `cli.mgl_fix_preview`, `gui.mgl_fix_preview`.

- [ ] T002 [US1] Write tests/mgl/fix_preview_check.cpp: every fixable code previewed with 0 changed bytes; lines before and after; notes from the song, from the plan or not available; passage and changes outside it; planted metre change and planted change of a locked phrase refused with their codes, a kept lock reported as kept; no fix, wrong number, passage outside the song; other errors left; JSON plan; the limit of 200 notes
- [ ] T003 [US1] Write include/midigenesis/orchestration/fix_preview.h and src/orchestration/fix_preview.cpp: the report of data-model.md, its text and its JSON (`mg.mgl.fix_preview/1`), with the lock check that guards saving (FR-001 to FR-005)
- [ ] T004 [US1] Add `mgl fix-preview` with its usage text to src/cli/mgl_cli.cpp and test options, exit codes 0, 2, 3 and 5, JSON and the unchanged input files in tests/mgl/fix_preview_cli.cmake (FR-006)
- [ ] T005 [US1] Add the button "Preview fix" to src/gui/mgl_editor.h and src/gui/mgl_editor.cpp (same condition as "Apply fix", bars of the section at the caret, spoken name, description) and its test to tests/gui/test_mgl_editor.cpp; add the control to tools/repo_check/data/ux/capability-map.md, tools/repo_check/data/ux/inventory.json and the generated control list (FR-007)

## Phase 3: User Story 2 - A repair turn says what is wrong and what must stay (P1)

**Goal**: typed counterexamples and a keep list, only on request. **Independent test**: `mgl.repair_counterexamples`, `cli.studio_mgl_repair_counterexamples`.

- [ ] T006 [US2] Write tests/mgl/repair_counterexamples_check.cpp: hard and soft, type, place, statement, required; keep list with and without a parsed plan; limits of 20; changed kept statements; planner request equal to the earlier one with the option off and ending with the block with it on (scripted provider)
- [ ] T007 [US2] Write include/midigenesis/mgl/counterexamples.h and src/mgl/counterexamples.cpp: "at most 20 of each are listed", hard first, the statements by first word outside blocks, text and JSON (`mg.mgl.counterexamples/1`) (FR-008 to FR-010)
- [ ] T008 [US2] Add `--counterexamples` to `mgl repair` in src/cli/studio/studio_mgl.cpp and test it, and the unchanged output without it, in tests/mgl/repair_counterexamples_cli.cmake (FR-011)
- [ ] T009 [US2] Add the option, off by default, to include/midigenesis/orchestration/llm_song_plan.h and src/orchestration/llm_song_plan.cpp (FR-012)

## Phase 4: User Story 3 - Four checks that fail one at a time (P2)

**Goal**: four separate tests with a planted fault each. **Independent test**: `mgl.fix_safety`, `mgl.fix_old_errors_unchanged`, `mgl.fix_corpus_unharmed`, `mgl.fix_formatter_shrink`.

- [ ] T010 [US3] Write tests/mgl/fix_separate_checks.cpp with the four parts of User Story 3, using the seeds of tests/r6/mgl/fixits/fixit_seeds.h and the corpus of tests/fixtures/mgl/corpus (FR-013)

## Phase 5: Polish

- [ ] T011 Describe the command, the option and the button in docs/mgl/README.md and docs/cli/README.md; regenerate the command reference, the studio catalogue and the interface index under tests/resources/generated
- [ ] T012 Take each guard of User Story 1 and 2 out once, record the failing test in specs/2708-mg-2708-extends-mg-750-machine-applicable-fixes-for-the-most-frequen/quickstart.md, restore the code
- [ ] T013 Run the language, command line, planner and editor tests and record the results in the same quickstart.md

## Dependencies

T001 first. T002 before T003, then T004 and T005. T006 before T007, then T008 and T009. T010 after T001 only. T011 to T013 last. User Story 3 can
be built beside the other two.

## Implementation strategy

User Story 1 stands alone and is delivered first; User Story 2 and User Story 3 follow in any order.
