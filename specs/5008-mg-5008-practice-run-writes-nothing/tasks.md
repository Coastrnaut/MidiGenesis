# Tasks: A practice run writes nothing, and an option without effect is refused

**Input**: Design documents from `specs/5008-mg-5008-practice-run-writes-nothing/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/practice-run.md, quickstart.md

**Tests**: asked for by SC-001 to SC-004. A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Add `folder_state` in `tests/cli/folder_state.cmake`: every file and folder below a folder, files with their hash

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - An older file survives (Priority: P1)

**Goal**: each `mgl` command takes its own options only. **Independent Test**: `cli.practice_run`, parts 1 and 2

- [ ] T002 [US1] Write parts 1 and 2 of `tests/cli/practice_run.cmake`: the options of each command read from the usage, the eleven lines of the research run, `patch` and `fill`; register `cli.practice_run` in `tests/cli/CMakeLists.txt`
- [ ] T003 [US1] Give each `mgl` command its own options in the table `verbs()` in `src/cli/mgl_cli.cpp` ("an option is in `valued` or `flags` exactly when the usage of the command names it")

## Phase 4: User Story 2 - "Nothing was written" is true (Priority: P1)

**Goal**: no `studio` command writes in a practice run. **Independent Test**: `cli.practice_run_studio`

- [ ] T004 [US2] Write the mode `practice` in `tests/cli/studio/catalog/catalog_check.cpp` and register `cli.practice_run_studio` in `tests/cli/studio/catalog/catalog.cmake`
- [ ] T005 [P] [US2] Add practice runs with full inputs to `tests/cli/range_cli.cmake`, `tests/cli/proof_d_record.cmake` and `tests/cli/studio/listen/listen_cli.cmake`; the packet's one also shows no source song
- [ ] T006 [US2] Write parts 4 and 5 of `tests/cli/practice_run.cmake`: `stats validate`, `theory fixtures`, and the list of sources that write
- [ ] T007 [P] [US2] Put the writes behind the practice run in `src/cli/studio/studio_listen.cpp` and `src/cli/studio/studio_listen_sheet.cpp`
- [ ] T008 [P] [US2] The same in `src/cli/studio/studio_metric_cards.cpp`, `src/cli/studio/studio_range.cpp` and `src/cli/studio/studio_stats_validate.cpp`
- [ ] T009 [P] [US2] The same in `src/cli/studio/studio_proof_d.cpp`; a run folder that is missing is no fault there

## Phase 5: User Story 3 - The factory's switches (Priority: P2)

**Goal**: a line meant as a trial moves no switch. **Independent Test**: `cli.practice_run`, part 3

- [ ] T010 [US3] Write part 3 of `tests/cli/practice_run.cmake` with the mock route
- [ ] T011 [US3] Refuse `--dry-run` for the other commands and name the written plan in the help in `src/cli/factory_batch_cli.cpp`

## Phase 6: Polish

- [ ] T012 [P] Write the rules in `docs/cli/README.md` and `docs/mgl/README.md`
- [ ] T013 Put each fault back with the plants P5008-1 to P5008-8 (kept outside the repository) and see its test fail: 1, 2 and 7 `cli.practice_run`; 3 and 4 `cli.listen_*`; 5 `cli.practice_run_studio`; 6 `cli.range`; 8 `cli.proof_d_record`
- [ ] T014 Run the existing tests of these commands without a change to an expected output (SC-003)

## Dependencies

T001 before T002, T005, T006 and T010. The stories don't depend on each other. T013 and T014 come last.

## Parallel Example

T007, T008 and T009 touch different files.

## Implementation Strategy

US1 first (work was lost there), then US2, then US3.
