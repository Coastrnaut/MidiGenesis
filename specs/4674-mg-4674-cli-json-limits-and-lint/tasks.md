# Tasks: A stopped campaign keeps its work, and plans are read by one rule

**Input**: Design documents from `specs/4674-mg-4674-cli-json-limits-and-lint/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stop-and-plan-reading.md, quickstart.md

**Tests**: asked for by the spec's table "Tests and planted faults". A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Add `src/platform/stop_request_windows.cpp` and `src/platform/stop_request_posix.cpp` to `mg_platform` in `src/CMakeLists.txt`

## Phase 2: Foundational

None. The stories don't need each other.

## Phase 3: User Story 1 - Stop a campaign without losing work (Priority: P1)

**Goal**: FR-001 to FR-005. **Independent Test**: `ctest -R "^(core.campaign_stop|cli.campaign_stop)$"`

- [ ] T002 [P] [US1] Write `tests/core_standalone/campaign_stop_check.cpp`: a stop in the first set with 0 generations, inside a generation, before the first job and after the last job, and the second signal in a program of its own; register `core.campaign_stop` in `tests/mcp/CMakeLists.txt`
- [ ] T003 [P] [US1] Write `tests/cli/campaign/test_campaign_stop.cpp`: a real Ctrl+C for the real program, its text and exit code 130, and the resumed campaign with the bytes of one that ran through; register `cli.campaign_stop` in `tests/cli/CMakeLists.txt`
- [ ] T004 [US1] Give `stopOnCtrlC()` in `include/midigenesis/core/stop_request.h`: the first signal sets the flag, "the flag never goes back", the next signal is answered by the system
- [ ] T005 [US1] Obey the flag after each song in `src/evolution/evolution.cpp`; the stop reason is "cancelled" also when the first set wasn't complete
- [ ] T006 [US1] Pass the flag, print "stopped after N of M jobs; continue with --resume DIR" and return 130 in `cmdCampaign` of `src/cli/main.cpp`

## Phase 4: User Story 2 - Every command reads a plan with the same limits (Priority: P2)

**Goal**: FR-006, FR-007, FR-009. **Independent Test**: `ctest -R "^(core.plan_limits|cli.plan_limits)$"`

- [ ] T007 [P] [US2] Write `tests/core_standalone/plan_limits_check.cpp`: 100,000 and 100,001 values, depth 32 and 33, through each reader, and a general JSON text of 100,001 values; register `core.plan_limits` in `tests/mcp/CMakeLists.txt`
- [ ] T008 [P] [US2] Write `tests/cli/plan_limits.cmake` for `mgl validate`, `format`, `compile` and `validate --lint`; register `cli.plan_limits` in `tests/cli/CMakeLists.txt`
- [ ] T009 [US2] Write `readPlanJson` in `src/mgl/ast_json.cpp` (declared in `include/midigenesis/mgl/ast.h`): size, depth, values, then "anything else that isn't JSON"; it never upgrades and never writes
- [ ] T010 [US2] Use it in `src/mgl/editor.cpp`, `src/mgl/format.cpp` and `src/mgl/input_kind.cpp`, and load plans with `loadPlanSource` in `src/cli/mgl_cli.cpp`

## Phase 5: User Story 3 - An old plan can be linted (Priority: P2)

**Goal**: FR-008. **Independent Test**: `core.plan_limits`, the old plans of `tests/fixtures/mgl/format`

- [ ] T011 [US3] Load as `mgl.validate` does in `runLint` of `src/mcp/tools/mgl_tools.cpp` and add the notes of the upgrade to the findings with `addDiagnosticFindings` in `src/mgl/lint.cpp`; `errors` and `ok` don't change by them

## Phase 6: Polish

- [ ] T012 [P] Say how a campaign stops, and exit code 130, in `docs/guides/build.md`
- [ ] T013 Put each fault of the spec's table back, one at a time, and see the named test fail
- [ ] T014 Run the existing tests of campaigns, `mgl`, the lint and `backlog.cap_0255.*` without a change to an expected output

## Dependencies

T001 before T004. T004 before T006. T009 before T010 and T011. T013 and T014 come last. The three stories are independent.

## Parallel Example

T002, T003, T007 and T008 write different files.

## Implementation Strategy

US1 first (only it loses work), then US2, then US3.
