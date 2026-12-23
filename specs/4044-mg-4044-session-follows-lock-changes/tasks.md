# Tasks: Roles that still have to run in a session know the locks as they are

**Input**: Design documents from `specs/4044-mg-4044-session-follows-lock-changes/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/following-locks.md

**Tests**: required (ledger criteria with a planted failure).

## Phase 1: Setup

- [x] T001 Check that MG-3947 and MG-3932 are on this branch and their tests pass (`test_session_locks`, `test_composer_session`)

## Phase 2: Foundational

- [X] T002 `withLocksOf` exact and `onlyLocksDiffer` instead of `onlyLocksAdded` in `src/orchestration/session_locks.cpp` and `include/midigenesis/orchestration/session_locks.h`; tests in `tests/unit/test_session_locks.cpp`: a removed lock of each kind is taken away, equal songs and songs with other locks count as the same, any other difference does not (D1, D4)
- [X] T003 `CompositionState::takeLocks(song)` in `src/orchestration/state.cpp` and `include/midigenesis/orchestration/state.h`: author `user`, kind `lock_update`, `orch.state.empty_change` when nothing differs; test in `tests/unit/test_orch_state.cpp` (D3)

## Phase 3: User Story 1 - A lock set while the session runs reaches the next role (Priority: P1)

**Goal**: request, copy and record tell the locks as they are. **Independent test**: a stand-in for the AI locks a track while it answers.

- [X] T004 [US1] Test `followsTheLocksOfTheOpenSong` in `tests/unit/test_orch_coordination.cpp`: five kinds of lock set and then removed while a role works; next request, copy and record; no reason of a region lock; a session without a change of locks sends the same bytes and writes the same record; parallel analysis roles get the locks once, together; steps and calls are those of a session without a change of locks (FR-010)
- [X] T005 [US1] `SessionConfig::openSong` and `Coordinator::followLocks` before each role, before the parallel roles and before the review, in `src/orchestration/coordinator.cpp` and `include/midigenesis/orchestration/coordinator.h` (FR-001 to FR-004)
- [X] T006 [US1] The open song for the run in `src/gui/composer_session.cpp` and `src/gui/composer_session.h`: copy behind a mutex, renewed on `changed()`, dropped when another song or branch is shown (D2)
- [X] T007 [US1] Test `locksDuringTheRunReachTheNextRole` in `tests/gui/test_composer_session.cpp`: classic song and song folder with the studio's delay of 500 ms; a lock before the approval of a plan (`lockBeforeThePlanIsApproved`) reaches the roles after it; another song drops the following (`anotherSongIsNotFollowed`)

## Phase 4: User Story 2 - A lock set during a role's work holds against its result (Priority: P1)

**Goal**: refused in the review, other changes stay. **Independent test**: the stand-in locks what its own answer changes.

- [X] T008 [US2] Test `lockDuringTheWorkRefusesItsChange` in `tests/unit/test_orch_coordination.cpp`: a role in the middle and the last role; another change stays and is staged; a lock that comes and goes refuses nothing; region locks that become unreadable refuse every change and the record says so
- [X] T009 [US2] Queued proposals move to the version with the new locks in `Coordinator::followLocks`, `src/orchestration/coordinator.cpp` (FR-005)

## Phase 5: User Story 3 - A lock that came and went leaves the session usable (Priority: P2)

**Goal**: approve after lock and unlock. **Independent test**: lock, unlock, approve.

- [X] T010 [US3] Test `lockSetDuringTheSession` in `tests/gui/test_composer_session.cpp` extended: a cleared lock leaves every waiting change approvable and is not brought back; an edited note is still refused as out of date; classic and folder
- [X] T011 [US3] `ComposerSessionService::approveRow` compares with `onlyLocksDiffer` in `src/gui/composer_session.cpp` (FR-006, FR-007)

## Phase 6: Polish

- [X] T012 FR-009 of `specs/3947-mg-3947-composer-session-song-locks/spec.md` and its contract say what MG-4044 replaces; so does amendment 003 of MG-3932 for its AC-3
- [x] T013 Run the tests of quickstart.md; all pass
- [x] T014 Plant the five faults of quickstart.md one by one, note which test fails, take each back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4044-results.md` (result: 6 of 6 tests of quickstart.md passed, planted faults caught: 4044a by followsTheLocksOfTheOpenSong, parallelRolesGetTheLocksTogether, lockDuringTheWorkRefusesItsChange and more; 4044b by parallelRolesGetTheLocksTogether, lockDuringTheWorkRefusesItsChange, unreadableLocksRefuseEveryChange; 4044c by takesOverLocks, seesOtherDifferencesThanLocks, followsTheLocksOfTheOpenSong and more; 4044d by anotherSongIsNotFollowed; 4044e by lockDuringTheWorkRefusesItsChange; 4044f by refusedChangeStaysWaiting, lockSetDuringTheSession, anotherSongIsNotFollowed; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4044-results.md)

## Dependencies

T002 and T003 before T005. T005 before T006 and T009. Story 3 needs T002 only.

## Strategy

Story 1 and story 2 share one function and are built together; story 3 is one comparison.
