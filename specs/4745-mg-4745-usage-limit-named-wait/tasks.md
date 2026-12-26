# Tasks: A song stopped by a usage limit is named so, and the advice is to wait (MG-4745)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/limit-advice.md, quickstart.md

**Tests**: required, written first. Boxes are ticked by the implementer from the implementer's own logs.

## Phase 1: Setup

- [ ] T001 Merge MG-4725 first (same lines in src/ai/provider/claude_cli_stream.cpp); note the commit in the first commit message
- [ ] T002 [P] Add made-up streams for the five cases to tests/fixtures/claude_cli/ (FR-010)

## Phase 2: Foundational

- [ ] T003 Test the five cases with a pinned and an alias arm, and a real second model with a limit, in tests/qt/test_claude_cli_stream.cpp; note which are green
  before any change (SC-001)
- [ ] T004 Move the limit finder into one function and call it without a result line, too, in src/ai/provider/claude_cli_stream.cpp (FR-001, FR-003, FR-004)

## Phase 3: User Story 1 - The limit is named in every form (P1)

**Independent Test**: T003 and T006.

- [ ] T005 [P] [US1] Test the ended continuation with the limit in its output, thinking only, and several texts, in tests/core_standalone/factory_run_check.cpp; see it red
- [ ] T006 [P] [US1] Write the user-path test cli.factory_limit_wait (pinned and alias arm, old folder, hash) in a new file under tests/cli/factory/ and register it in
  tests/cli/CMakeLists.txt; see it red
- [ ] T007 [US1] Let the limit replace `cli.continued` in src/ai/factory/factory_run.cpp:1423-1428 (FR-002)
- [ ] T008 [US1] Name every kept file in src/ai/factory/factory_run.cpp:1642-1645 (FR-005)

## Phase 4: User Story 2 - The advice is to wait (P1)

**Independent Test**: advices of all five limit kinds.

- [ ] T009 [P] [US2] Test the advice of each limit kind, reset known, unknown and past, in tests/core_standalone/factory_run_check.cpp (SC-002, SC-004); see it red
- [ ] T010 [US2] Write `limitAdvice` and use it for `next_action` and the run's message in src/ai/factory/factory_run.cpp (FR-006); no change to holds (FR-009)
- [ ] T011 [US2] Ask before the rerun in src/gui/factory_run_page.cpp:410-435, test in tests/gui/ (FR-007)

## Phase 5: User Story 3 - Old records are shown rightly (P2)

**Independent Test**: planted old folders; same bytes afterwards.

- [ ] T012 [US3] Add `usageLimitOf` beside `safetyStopOf` in src/ai/factory/factory_cells.cpp and its note in src/ai/factory/factory_run.cpp:909,
  src/ai/factory/factory_watch.cpp and src/gui/factory_run_page.cpp (FR-008, SC-003)

## Phase 6: Polish

- [ ] T013 [P] Update docs/cli/README.md (FR-011)
- [ ] T014 Plant each fault of the table in spec.md; keep patch and CTest log in C:/GIT/MidiGenesis-tmp/spec-uncertain/planted/
- [ ] T015 Run the area tests of quickstart.md through cmake/build_token.cmake with the test pool; keep the log

## Dependencies

T001 to T004 first. Story 1 before story 2 (same file). Story 3 needs T004 and T010.

## Parallel examples

T005 and T006; T009 beside T011.

## Implementation strategy

First delivery: phases 1 to 4. Story 3 follows in the same part.
