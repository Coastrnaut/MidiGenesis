# Tasks: A test program started directly is guarded too

**Input**: Design documents from `specs/4742-mg-4742-direct-test-start-guard/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/direct-start.md

**Tests**: required (SC-005). The tests start the runners with `--live-call-guard` only; no test program runs without the guard.

## Phase 1: Setup

- [ ] T001 Find the direct starts in `.github/workflows/windows-ci.yml`, `linux-ci.yml` and `macos-ci.yml` and the test programs outside the three runners; record both in `specs/4742-mg-4742-direct-test-start-guard/research.md` (R3, R5; FR-008)

## Phase 2: Foundational

- [ ] T002 Add the option `--live-call-guard` to `tests/support/mg_test_runner_main.cpp`, with the contract's two lines and status 0 (FR-004)

## Phase 3: User Story 1 - Running a test by hand is safe (P1)

**Goal**: a runner started without the variable is guarded.

**Independent Test**: each runner, started with the variable absent and empty, prints `MG_NO_LIVE_CALLS=1 guard=on`.

- [ ] T003 [US1] Write `tests/governance/no_live_calls/direct_start.cmake` and register `core.direct_start_guard` in `tests/r6/end_user_paths/end_user_paths.cmake`: every built runner with the variable absent, empty and `1`, expecting "guard on" and 0 lines on standard error (SC-001, SC-002)
- [ ] T004 [US1] Set the variable first in `prepareHeadlessStart` in `tests/support/mg_headless.h`: "absent, empty" becomes `1`, 0 lines (FR-001)

## Phase 4: User Story 2 - A person can still turn it off on purpose (P1)

**Goal**: exactly `0` turns the guard off and is announced.

**Independent Test**: the test of T003 with `0`, `true` and `01`.

- [ ] T005 [US2] Add the values `0`, `true` and `01` to `tests/governance/no_live_calls/direct_start.cmake`, each with exactly 1 line on standard error (SC-002)
- [ ] T006 [US2] Keep `0` with one line and turn "anything else" into `1` with one line naming the value, in `tests/support/mg_headless.h` (FR-002, FR-003)
- [ ] T007 [P] [US2] Show how to turn the guard off for `hybrid_run` and `provider_smoke` in `docs/guides/ai-composer.md`, and describe the rule in `docs/guides/build.md` (FR-007)

## Phase 5: User Story 3 - Build checks are guarded in every step (P1)

**Goal**: the variable is set for the whole of each workflow.

**Independent Test**: `governance.no_live_calls_env` passes on the 3 files and refuses 2 planted copies.

- [ ] T008 [US3] Add the workflow check with its 2 planted copies to `tests/governance/no_live_calls/no_live_calls.cmake` (FR-005, SC-003)
- [ ] T009 [P] [US3] Set `MG_NO_LIVE_CALLS: '1'` in the top-level `env:` of `.github/workflows/windows-ci.yml`, `linux-ci.yml` and `macos-ci.yml` (FR-005)

## Phase 6: User Story 4 - No test can quietly drop the guard (P1)

**Goal**: the second list of settings is read.

**Independent Test**: a planted test with `MG_NO_LIVE_CALLS=unset:` is refused by name.

- [ ] T010 [US4] Add planted cases to the self-test in `tools/repo_check/checks/no_live_calls.cpp` and a real planted CTest project to `tests/governance/no_live_calls/no_live_calls.cmake`: `unset:`, `set:0`, `set:1`, `reset:`, a lower-case name, and a list with other variables only (FR-006, SC-004)
- [ ] T011 [US4] Refuse those entries in `tools/repo_check/checks/no_live_calls.cpp`, naming the test and the entry (FR-006)

## Phase 6b: Tools that can start a real program (P1, lead's finding 2026-12-25)

**Goal**: the tool loop starts marked stand-ins only, except in a consented `mg_real_run`.

**Independent Test**: `test_cli_tool_loop onlyStandInsStartWithoutTheVariable`.

- [ ] T015 [US1] Add `onlyStandInsStartWithoutTheVariable` to `tests/qt/test_cli_tool_loop.cpp` with a file that is no program (SC-006)
- [ ] T016 [US1] Refuse unmarked programs in `tests/tools/cli_bridge/cli_tool_loop.cpp` unless the caller asked for a real one; ask for it in `tests/tools/real_validation.cpp` only when the run is not a mock (FR-009)
- [ ] T017 [US1] Keep the variable as given in `tests/tools/real_validation_main.cpp` through `tests/support/mg_headless.h`, and check it in `tests/cmake/real_run_split_test.cmake` (FR-010)
- [ ] T018 [US1] Resolve the program once and start exactly the file whose marker was read, in `tests/tools/cli_bridge/cli_tool_loop.cpp`; test `aFolderWithTheProgramsNameHidesNothing` in `tests/qt/test_cli_tool_loop.cpp` (FR-009, SC-006)
- [ ] T019 [US3] Set the variable on the two `env -i` lines of `.github/workflows/linux-ci.yml` and refuse any other `env -...` in `tests/governance/no_live_calls/no_live_calls.cmake`, with a planted copy (FR-005, SC-003)

## Phase 7: Polish and evidence

- [ ] T012 Build the runners and `mg_repo_check`; run `core.direct_start_guard`, `governance.no_live_calls_env`, the check program's self-test and the workflow policy tests in `tests/cmake`; logs in `C:/GIT/MidiGenesis-tmp/w-4741/`
- [ ] T013 Plant one fault per rule and show its test red, then green again: start routine sets nothing; `0` is not announced; an unknown value is kept; a workflow without the setting; the second list not read; the tool loop asking only for the variable (SC-005)
- [ ] T014 Run the product guards (`ctest --preset agent-ninja-product`), except the tests that MG-4741 leaves to the gate, and record each test whose result differs from the parent commit

## Dependencies

T002 before T003. T003 before T004 (seen red first), T005 before T006, T008 before T009, T010 before T011. T012 to T014 last.

## Parallel examples

T007 and T009 touch files of no other task. Stories 3 and 4 do not depend on stories 1 and 2.

## Implementation strategy

Story 1 first: it closes the gap for direct starts. Stories 2 to 4 follow in the same part; the feature joins as a whole.
