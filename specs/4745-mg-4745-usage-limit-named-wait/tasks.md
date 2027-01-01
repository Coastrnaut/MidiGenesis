# Tasks: A song stopped by a usage limit is named so, and the advice is to wait (MG-4745)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/limit-advice.md, quickstart.md

**Tests**: required, written first. Boxes are ticked by hand from the implementer's own logs. This feature joins alone; MG-4725 follows its rule.

## Phase 1: Setup

- [ ] T001 [P] Add made-up streams to tests/fixtures/claude_cli/ and name them in its README.md: thinking only then the limit; the limit without a result line; a
  rejected event, then an answer, with and without a result line; a rejected event with extra usage and nothing after it; a second model, then the limit (FR-010)

## Phase 2: Foundational

- [ ] T002 Test the five cases with a pinned and an alias arm, a second model with a limit, an answer after a rejected event with and without a result line, and extra
  usage, in tests/qt/test_claude_cli_stream.cpp; note which are green before any change (SC-001, SC-005)
- [ ] T003 Make one helper of the limit search in src/ai/provider/claude_cli_stream.cpp that looks only at what follows the last model output; call it also without a
  result line; name an earlier sign in the messages of `cli.uncertain` and `cli.network` (FR-001, FR-003, FR-004)

## Phase 3: User Story 1 - The limit is named in every form (P1)

**Goal**: every ending by a limit has the limit's code. **Independent Test**: T002 and T005.

- [ ] T004 [P] [US1] Test an ended continuation with a limit in `out.limit`, thinking only, and several texts, in tests/core_standalone/factory_run_check.cpp; see it red
- [ ] T005 [P] [US1] Write the user-path test cli.factory_limit_wait (real command and stand-in; pinned and alias arm; an arm without continuation; an answer after a
  rejected event; closing message; planted old folders with a hash) in tests/cli/factory/test_factory_limit_wait.cpp, register it in tests/cli/CMakeLists.txt; see it red
- [ ] T006 [US1] Let the limit in `out.limit` replace `cli.continued`, and drop it for endings without a limit code, before `classify` in
  src/ai/factory/factory_run.cpp (FR-002)
- [ ] T007 [US1] Store `limit_answers` ("the number of answers of the model before the limit, 0 or more; only beside `limit`") and list every kept file once in
  src/ai/factory/factory_run.cpp (FR-005)

## Phase 4: User Story 2 - The advice is to wait (P1)

**Goal**: no advice leads to a second payment. **Independent Test**: advices of all five limit kinds.

- [ ] T008 [P] [US2] Test the advice of each limit kind, reset known, unknown and past, answers 0, 1, 2 and not known, and the closing message, in
  tests/core_standalone/factory_run_check.cpp (SC-002, SC-004); see it red
- [ ] T009 [US2] Write `limitAdvice` in src/ai/factory/factory_limit.cpp and use it for `next_action`, the stop and pause messages and the closing message for open cells
  in src/ai/factory/factory_run.cpp, and for the closing message in src/ai/factory/factory_interleave.cpp (FR-006); no change to holds (FR-009)
- [ ] T010 [P] [US2] Test the question before a rerun, for answers known, not known and none, in tests/gui/test_factory_panel.cpp; see it red
- [ ] T011 [US2] Ask before the rerun in src/gui/factory_run_page.cpp, `rerunSelected` and `makeRerunQuestion` (FR-007)

## Phase 5: User Story 3 - Old records are shown rightly (P2)

**Goal**: old records tell the cause. **Independent Test**: planted old folders in T005; same bytes afterwards.

- [ ] T012 [US3] Write `usageLimitOf` in src/ai/factory/factory_limit.cpp and call it from `cellStates` in src/ai/factory/factory_run.cpp; show the note in `runStatus`,
  in `attention` of src/ai/factory/factory_watch.cpp and in src/gui/factory_run_page.cpp (FR-008, SC-003)

## Phase 6: Polish

- [ ] T013 [P] Update docs/cli/README.md (FR-011)
- [ ] T014 Plant each fault of the table in spec.md; keep patch and CTest log in C:/GIT/MidiGenesis-tmp/w-4730/4745/planted/
- [ ] T015 Run the tests of quickstart.md and the area tests through cmake/build_token.cmake with the test pool; keep the log
- [ ] T016 Renew the generated lists (docs/lab/engineering/reports/test-audit.json and the test census) in a separate last commit

## Dependencies

T001 to T003 first. Story 1 before story 2 (same file). Story 3 needs T003 and T009.

## Parallel examples

Story 1: T004 and T005. Story 2: T008 and T010.

## Implementation strategy

First delivery: phases 1 to 4. Story 3 follows in the same part.

## Phase 7: Convergence

- [ ] T017 Test in tests/core_standalone/factory_interleave_check.cpp that the closing message of an interleave with a model limit names `factory status` and no rerun command, per FR-006 (partial)
- [ ] T018 Test in tests/gui/test_factory_panel.cpp that the Run page shows the note and the new advice for an old record, and that no byte of the folder changes, per US3/AC1 and SC-003 (partial)
