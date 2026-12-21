# Tasks: Each stage of a compose reports its progress and time

**Input**: Design documents from `specs/3019-mg-3019-cap-cli-mcp-progress-output-eng/`

## Phase 1: Setup

- [ ] T001 Register `backlog.cx016_0216.ac01_stage_progress_and_time` and `cli.compose_progress` in tests/task_runs.cmake

## Phase 2: User Story 1 - A person sees where a compose is (P1)

**Goal**: every stage reports progress and time; deferred parts are marked.

**Independent test**: composes with and without a limit, planted reports.

- [ ] T002 [US1] Write tests/core_standalone/stage_progress_check.cpp: all stages, exact deferred counts, same song, planted reports (FR-001..FR-004, FR-006, SC-001..SC-004)
- [ ] T003 [US1] Add StageProgress and FullSongOptions::onStage in include/midigenesis/orchestration/full_song_workflow.h and call it in src/orchestration/full_song_workflow.cpp (FR-001..FR-004, FR-006)
- [ ] T004 [US1] Add `--progress` to `compose` in src/cli_ws/ws_cli.cpp: lines on the error stream, `progress` in the JSON report (FR-005)
- [ ] T005 [US1] Write tests/cli/compose_progress.cmake (FR-005, FR-006)
- [ ] T006 [US1] Build, run both tests and time_stop_check, record in specs/3019-mg-3019-cap-cli-mcp-progress-output-eng/evidence/run.md

## Phase 3: Polish

- [ ] T007 Describe the flag in docs/cli/README.md
- [ ] T008 Reviewed entry in tests/r6/end_user_paths/honesty-reasons.json

## Dependencies

T003 before T004; T002 and T005 before T006; T007 and T008 last.

## Implementation strategy

One story; it is the whole feature.
