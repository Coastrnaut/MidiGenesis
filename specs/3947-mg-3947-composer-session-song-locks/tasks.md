# Tasks: Composer session starts with the locks of the open song, or refuses before any request

**Input**: Design documents from `specs/3947-mg-3947-composer-session-song-locks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/session-locks.md, quickstart.md

**Tests**: asked for by the ledger acceptance (AC-1 to AC-4) and by SC-005.

## Phase 1: Setup

- [X] T001 Read `src/gui/composer_session.cpp` (start, resume, approval, stored candidates), `src/orchestration/coordinator.cpp`
  (the provider of a role step) and `src/orchestration/lock_check.cpp`; note any deviation from research.md there

## Phase 2: Foundational

- [X] T002 Write `tests/unit/test_session_locks.cpp`: `lockedMusicText` (each kind of lock with its bars, empty without locks, at
  most 1500 characters, "and N more", no reason of a region lock), `withLocksOf` (each kind; a track by number and by name; a
  lock without a partner stays missing; the same bytes without locks), `onlyLocksAdded` (added, cleared, added with a changed
  note, equal), `compileOverSong` (kept; refused by the compiler; refused by the rule; other tempo; a plan with an error of its
  own; unreadable region locks), `LockNotedProvider` (system text only)
- [X] T003 Write `include/midigenesis/orchestration/session_locks.h` and `src/orchestration/session_locks.cpp` after
  contracts/session-locks.md (FR-001, FR-003, FR-005, FR-008)

## Phase 3: User Story 1 - changes that can be used (P1)

**Goal**: a session over a song with locks starts with them, says so to its roles, and yields a change that can be approved.

**Independent test**: `test_composer_session` `sessionKeepsTheLocksOfTheSong`.

- [X] T004 [US1] Test in `tests/gui/test_composer_session.cpp`: locked track, locked section and region lock, classic song and
  song folder (6 cases), with a counting practice provider: the first snapshot has the lock and the locked music, each request
  has the lock text, one change is approved, the locked music is the same; an interrupted run that is resumed over a locked track
  has the lock too (AC-1, SC-001, FR-001)
- [X] T005 [P] [US1] Test in `tests/unit/test_orch_coordination.cpp`: the lock text is in every role request, before the privacy step
  replaces the track names in it (FR-005, FR-006)
- [X] T006 [US1] `src/orchestration/coordinator.cpp`: put `LockNotedProvider` in front of the role's provider when the score of the
  snapshot has locks
- [X] T007 [US1] `src/gui/composer_session.cpp`: `compilePlan` takes the open song and uses `compileOverSong`, for brief, plan and
  resumed runs

## Phase 4: User Story 2 - a refused start costs nothing (P1)

**Independent test**: `test_composer_session` `lockedSongRefusesTheStart`.

- [X] T008 [US2] Test in `tests/gui/test_composer_session.cpp`: brief over a locked track; a plan that changes a locked section and
  one that changes a region lock; classic song and song folder: 0 requests, no consent question, the message names the lock and
  both ways on, a session listed before and its stored record are unchanged (AC-2, SC-002, FR-004)
- [X] T009 [US2] `src/gui/composer_session.cpp`: the refusal text of the contract, before `mayReplaceRestored()` and before a
  provider is chosen

## Phase 5: User Story 4 - songs without locks are untouched (P1)

**Independent test**: `test_orch_coordination` `songWithoutLocksSendsTheSameBytes`.

- [X] T010 [P] [US4] Test in `tests/unit/test_orch_coordination.cpp`: the requests of a session over a song without locks are, byte for
  byte, those of a run whose provider is called without the new step (AC-4, SC-003)

## Phase 6: User Story 3 - a lock set during the session (P2)

**Independent test**: `test_composer_session` `lockSetDuringTheSession`.

- [X] T011 [US3] Test in `tests/gui/test_composer_session.cpp`, classic song and song folder: lock a track after the session ran; the
  change that alters it is refused by name and keeps waiting; a change to another track is taken and the lock is in the song; a
  second change to the locked track is refused; after a changed note or a cleared lock the approval is out of date (AC-3, SC-004)
- [X] T012 [US3] `src/gui/composer_session.cpp`: approval and stored candidates use `withLocksOf`; the version check accepts
  `onlyLocksAdded`
- [X] T013 [US3] Adapt `refusedPlanStaysWaiting` and `refusedChangeStaysWaiting` (MG-3932) in `tests/gui/test_composer_session.cpp`:
  the lock is set after the session was prepared, because a session over a locked song now keeps the lock or does not start;
  record it in `specs/3932-mg-3932-composer-refused-approval-waits/amendments/002.md`

## Phase 7: Polish

- [x] T014 Configure, build and run the tests of quickstart.md and the other session tests (`ai_song_flow`, resume, workspace session)
- [x] T015 Plant the four faults of quickstart.md one by one, note which test fails, take each back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3947-results.md` (result: 9 of 9 tests of quickstart.md passed, planted faults caught: 3947a by sessionKeepsTheLocksOfTheSong, lockedSongRefusesTheStart, refusedBriefOffersTheOpenPlan and more; 3947b by lockedSongRefusesTheStart, refusedBriefOffersTheOpenPlan, noOfferWithoutThePlanOfTheSong and more; 3947c by lockSetDuringTheSession, lockBeforeThePlanIsApproved, staleApprovalAndUndo; 3947d by namesWhatIsLocked, songWithoutLocksSendsTheSameBytes, followsTheLocksOfTheOpenSong and more; 3947e by refusedChangeStaysWaiting, lockSetDuringTheSession, offerEndsWithTheSong; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3947-results.md)

## Dependencies

T001 → T002 → T003 → stories. US1 before US2 (same function) and before US3. US4 needs T006. T014 and T015 last.

## Parallel opportunities

T005 and T010 are in another test file than T004, T008 and T011.

## Implementation strategy

Stories 1 and 2 are the smallest useful step, since they stop the loss of money. Story 3 follows in the same branch.
