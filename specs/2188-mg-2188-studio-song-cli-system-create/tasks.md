# Tasks: After a local repair the global checks run again on the whole song

**Input**: Design documents from `specs/2188-mg-2188-studio-song-cli-system-create/`

## Phase 1: Setup

- [ ] T001 Register `backlog.cap_0550.ac01_re_check_whole_song_after_local_repa` in tests/task_runs.cmake and include it from tests/CMakeLists.txt

## Phase 2: User Story 1 - A repair that harms another place is not kept (P1)

**Goal**: the run log shows all global checks after every repair, and a harmful repair is refused by name.

**Independent test**: three authored runs and three planted logs.

- [ ] T002 [P] [US1] Write the three cases in tests/orchestration/recheck/whole_song/ (FR-001, FR-003, FR-004)
- [ ] T003 [US1] Write judge() and the three runs in tests/orchestration/recheck/whole_song_recheck.cmake (FR-001..FR-004, SC-001, SC-002)
- [ ] T004 [US1] Planted logs in the same script: only the repaired span, no re-check step, a broken check called kept (FR-005, SC-003)
- [ ] T005 [US1] Run the test and record it in specs/2188-mg-2188-studio-song-cli-system-create/evidence/run.md

## Phase 3: Polish

- [ ] T006 Reviewed entry in tests/r6/end_user_paths/honesty-reasons.json if governance.r6_test_honesty asks for one

## Dependencies

T001 and T002 first; T003 after T002; T004 after T003; T005 after T001 to T004; T006 last.

## Implementation strategy

One story; it is the whole feature.
