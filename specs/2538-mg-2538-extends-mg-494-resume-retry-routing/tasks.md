# Tasks: See what an interrupted run left, and trace a failed run to its step and role

**Input**: Design documents from `specs/2538-mg-2538-extends-mg-494-resume-retry-routing/`

## Phase 1: Setup

- [x] T001 Register the three tests in tests/task_runs.cmake

## Phase 2: User Story 1 - See that a run was interrupted (P1)

**Goal**: `info` names the state and the drafts. **Independent test**: three sessions with written answers.

- [x] T002 [US1] Write tests/cli/interrupted_info.cmake (FR-001, FR-002, SC-002)
- [x] T003 [US1] Add the interrupted state and the drafts to `info` in src/cli_ws/ws_cli.cpp (FR-001, FR-002)

## Phase 3: User Story 2 - Trace a failed run (P1)

**Goal**: one step per request with separate labels. **Independent test**: known histories, planted wrong tables.

- [x] T004 [US2] Write the trace mode of tests/core_standalone/run_trace_check.cpp (FR-003..FR-007, FR-009, SC-001, SC-004)
- [x] T005 [US2] Write include/midigenesis/orchestration/run_trace.h and src/orchestration/run_trace.cpp (FR-003..FR-007)
- [x] T006 [US2] Add `--trace` to `info` in src/cli_ws/ws_cli.cpp (FR-003)

## Phase 4: User Story 3 - Know the two retry rules (P2)

**Goal**: one table that matches the behaviour. **Independent test**: every row asked of both rules.

- [x] T007 [US3] Write the table in docs/guides/ai-composer.md and the retry mode of tests/core_standalone/run_trace_check.cpp (FR-008, SC-003)

## Phase 5: Polish

- [x] T008 Describe `info --trace` in docs/cli/README.md and regenerate tests/resources/generated/reference/interfaces/interface-index.json
- [x] T009 Run the new and the existing tests, record in specs/2538-mg-2538-extends-mg-494-resume-retry-routing/evidence/run.md

## Dependencies

T005 before T006; T008 and T009 last. The stories do not depend on each other.

## Implementation strategy

Story 1, story 2, story 3.
