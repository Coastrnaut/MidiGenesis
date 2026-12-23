# Tasks: A locked song refuses the AI song request before the planning request is sent

**Input**: Design documents from `specs/4043-mg-4043-lock-check-before-paid-plan/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/refusals.md

**Tests**: required (ledger criteria with planted failures).

## Phase 1: Setup

- [x] T001 Check that MG-3947 (`compilePlan` over the open song in `src/gui/composer_session.cpp`) is on this branch and its tests pass

## Phase 2: Foundational

- [x] T002 Move the planning part of `SongSessionPlanner::planOffline` unchanged into `builtInPlan(base)` in `src/orchestration/llm_song_plan.cpp` and `include/midigenesis/orchestration/llm_song_plan.h` (D2)
- [x] T003 Add `standInPlanText(base)` to `src/composer/ai_song_flow.cpp` and `include/midigenesis/composer/ai_song_flow.h` (D2)
- [x] T004 Add `ComposerSessionService::lockInTheWayOf(planText)` to `src/gui/composer_session.cpp` and `src/gui/composer_session.h` (D3)

## Phase 3: User Story 1 - No payment for a plan that the song cannot take (Priority: P1)

**Goal**: refuse before the request. **Independent test**: a locked song and a counting stand-in for the AI.

- [x] T005 [P] [US1] Test `standInPlanText` in `tests/core_standalone/ai_song_flow_check.cpp`: it has the brief's tempo and metre, is empty for a brief that cannot be planned, and stores nothing
- [x] T006 [US1] Test `lockedSongIsNotAsked` in `tests/gui/test_ai_song_flow.cpp`: track, section, chord, note and region lock, unreadable locks; no call, no connection asked for, no request event, no reservation, the lock named, brief saved, earlier plan kept, offline not offered; after unlocking one request
- [x] T007 [US1] Test `lockThatThePlanKeepsIsAsked` in `tests/gui/test_ai_song_flow.cpp`: a lock that the stand-in keeps and a song without locks are asked, with the same request bytes
- [x] T008 [US1] Check in `AiSongFlow::askForPlan` after the brief is saved and before the connection, in `src/gui/ai_song_flow.cpp` (FR-001 to FR-003, D4)

## Phase 4: User Story 2 - A lock set in the meantime (Priority: P1)

**Goal**: refuse the approval, keep the plan. **Independent test**: lock during the answer, approve, unlock, approve again.

- [x] T009 [US2] Test `lockSetDuringTheRequest` in `tests/gui/test_ai_song_flow.cpp`: also for the built-in plan; no adoption, no session, song unchanged, plan and choices kept, second approval after unlocking works without a request
- [x] T010 [US2] Check in `AiSongFlow::approvePlan` before `adoptAndStart` in `src/gui/ai_song_flow.cpp` (FR-004, FR-005, D5)

## Phase 5: Polish

- [x] T011 Build and run `ctest -R "ai_song_flow|llm_song_plan|llm_plan|composer_session"`, results in `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4043-results.md` (result: 9 of 9 tests of quickstart.md passed, planted faults caught: 4043a by lockedSongIsNotAsked; 4043b by lockSetDuringTheRequest; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4043-results.md)
- [x] T012 Plant and take back both failures of quickstart.md (SC-004, SC-005), results in `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4043-results.md` (result: 9 of 9 tests of quickstart.md passed, planted faults caught: 4043a by lockedSongIsNotAsked; 4043b by lockSetDuringTheRequest; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4043-results.md)

## Dependencies

T001, then T002 to T004, then story 1, then story 2 (same file), then T011 and T012.

## Parallel Example

T005 (core) beside T006 and T007 (window).

## Implementation Strategy

Story 1 alone already saves the person's money; story 2 saves the plan. Both land together.
