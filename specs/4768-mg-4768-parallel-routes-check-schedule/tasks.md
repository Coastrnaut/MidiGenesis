# Tasks: Overlapping role tasks are refused before any paid call, on every route (MG-4768)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/overlap.md

**Tests**: asked for by the spec (one planted pair per route, songs that work today).

## Phase 1: Foundational

- [ ] T001 Add `ParallelOptions::allowDeclaredOverlap` (bool, false, last field) and name `orch.schedule.overlap` and `orch.schedule.scope` among the refusals in include/midigenesis/orchestration/parallel_roles.h
- [ ] T002 Check the declared scopes of the writing jobs with `validateRoleSchedule` after the existing refusals and before any worker in src/orchestration/parallel_roles.cpp

## Phase 2: User Story 2 - No route goes round the check (P1)

**Goal**: every run of role tasks side by side is checked. **Independent test**: planted pair, 0 calls.

- [ ] T003 [US2] Plant a pair side by side, for all parts, for the whole song, and beside a reading task, and a single task with impossible bars, in tests/workspace/role_schedule/mg4768_overlap_routes_check.cpp
- [ ] T004 [US2] Add the test seam `RealisationOptions::declaredScope` in include/midigenesis/orchestration/concurrent_realisation.h and plant a pair with it in tests/workspace/role_schedule/mg4768_overlap_routes_check.cpp
- [ ] T005 [US2] Declare the overlap where a check tests the later conflict rule, in tests/core_standalone/parallel_roles_check.cpp and tests/workspace/role_schedule/role_schedule_check.cpp

## Phase 3: User Story 1 - A whole song with overlapping tasks costs nothing (P1)

**Goal**: the pair is found before the first stage. **Independent test**: a pair in the last stage, 0 requests, no draft.

- [ ] T006 [US1] Add `FullSongOptions::planWindows` (empty = `studyWindows`, test seam) in include/midigenesis/orchestration/full_song_workflow.h
- [ ] T007 [US1] Check all windows with their own bars before the skeleton draft in src/orchestration/full_song_workflow.cpp
- [ ] T008 [US1] Plant a pair in the orchestration stage, and a pair of a bass task and an orchestration task (two stages), and count requests and drafts in tests/workspace/role_schedule/mg4768_overlap_routes_check.cpp

## Phase 4: User Story 3 - Songs that work today keep working (P1)

**Goal**: no refusal, same music. **Independent test**: every shipped style composes.

- [ ] T009 [US3] Put a window whose declared bars meet an earlier window of the same part into the next batch in `stageBatches` of src/orchestration/full_song_workflow.cpp
- [ ] T010 [US3] Compose every style of `genreProfiles()` offline, the reference study, and examples/morning_canon.mgl through the realisation, and a song whose note rings over a whole window, in tests/workspace/role_schedule/mg4768_overlap_routes_check.cpp

## Phase 5: Polish

- [ ] T011 Register the checks in tests/workspace/CMakeLists.txt
- [ ] T012 Plant the missing check once per route (batch; whole song; whole song checked per stage; ringing window kept in its batch) and record the red results
- [ ] T013 Run the feature's tests, the orchestration, compose and MCP song tests, and `ctest --preset agent-ninja-product`

## Dependencies & Execution Order

T001, T002 first. US2 and US1 then stand alone; T009 belongs with T002, because the batch check would otherwise refuse a ringing window.
T012 and T013 need a build and come last.

## Parallel Opportunities

T003, T004, T008 and T010 are separate cases of one file; T005 is independent of them.

## Implementation Strategy

MVP: T001, T002, T009 (the guard without a song being refused by mistake), then the early check of the whole song, then the sweep.
