# Tasks: Stable request and attempt ids across resume (MG-2775)

**Input**: Design documents from `specs/2775-mg-2775-extends-mg-1218-cli-checkpoint-and-resume/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/wire-request-ids.md, quickstart.md

**Tests**: requested by the spec (`backlog.r8_502.ac01`).

## Phase 1: Setup

- [X] T001 Register `backlog.r8_502.ac01` as `mg_qt_tests test_real_validation_cli stableRequestIdsAcrossResume` (TIMEOUT 900, QT_QPA_PLATFORM=offscreen) in tests/qt/CMakeLists.txt beside the test_real_validation_cli block

## Phase 2: Foundational

- [X] T002 Add a thread-local `t_requestKey` and a helper `stampRequest(Json&, const std::string& key)` in tests/tools/real_validation.cpp that writes `request_key` and `attempt` only when key is not empty (`attempt` is the run's `--attempt`, 1..99), declared before WireGuard

## Phase 3: User Story 1 - One request keeps one name across a resume (P1)

**Goal**: FR-001..FR-005, SC-001..SC-003. **Independent test**: `backlog.r8_502.ac01`.

- [X] T003 [US1] In tests/tools/real_validation.cpp ReplayProvider::send: set `t_requestKey` to the checkpoint key around the inner send (cleared after, also on early returns); stamp the `uncertain_not_resent` and `replay_refused` wire lines; write a `replayed` wire line (`event`, `key`, stamp, `utc`) when a saved answer is served
- [X] T004 [US1] In tests/tools/real_validation.cpp WireGuard: stamp the `dispatch` and `result` wire lines with `t_requestKey`; leave `id` unchanged
- [X] T005 [US1] In tests/tools/real_validation.cpp runCliLoopCell: stamp the `dispatch`, `result`, `loop_replayed`, `uncertain_not_resent` and `replay_refused` wire lines with `cpKey`
- [X] T006 [US1] Add the slot `stableRequestIdsAcrossResume` in tests/qt/test_real_validation_cli.cpp: run 1 (`--attempt 3`, checkpoint, tool_use, fakes) collects request_key -> attempt from its dispatch lines (each key once, every dispatch and result line stamped); drop the last `loop_answer` from the checkpoint; run 2 (same command) names every run-1 key on a `loop_replayed`, `replayed` or `uncertain_not_resent` line with attempt 3, has at least one `loop_replayed` and one `uncertain_not_resent`, and no `dispatch` line for those keys; a run without a checkpoint writes no `request_key`

## Phase 4: Polish & Cross-Cutting

- [X] T007 Build `mg_qt_tests` and `mg_core_tests` through the build token; run `^(backlog\.r8_502\.ac01|test_real_validation_cli|test_real_validation_plan_limit|test_real_validation_connect)$`; all pass
- [X] T008 Planted fault (FR-007): make `stampRequest` write nothing, rebuild, confirm `backlog.r8_502.ac01` fails, revert and record it in the commit message
- [X] T009 Confirm no golden or fixture changed (`git diff --stat` limited to tests/resources and tests/fixtures) and run `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 (one tool file; nothing [P]).

## Implementation Strategy

One story: stamp the lines, add the slot, build once, run, plant.
