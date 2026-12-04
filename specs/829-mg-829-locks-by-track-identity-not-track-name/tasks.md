# Tasks: Locks by track identity, not track name (MG-829, R6-253)

**Input**: Design documents from `specs/829-mg-829-locks-by-track-identity-not-track-name/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/lock-identity.md, quickstart.md

**Tests**: required (test-first). Each named test is written and registered before the code it guards and must fail
against the unfixed code on the scenarios marked "fails before".

## Phase 1: Setup

- [X] T001 Create tests/r6/locks_identity/fixtures.h with the shared Qt-free fixtures: the duplicate-name song (two tracks named Piano on channels 0 and 1, four notes each, ids allocated), a variant with every track id 0, a variant with a duplicated track id, the canon fixture (MGL example `theme_development` compiled offline, ECHO renamed LEAD) and note-edit / tempo-change / lock helpers
- [X] T002 Register `core.r6_lock_by_track_id`, `core.r6_lock_duplicate_names` and `core.r6_lock_id_migration` (mg_core_tests runner, PASS_REGULAR_EXPRESSION "<program>: OK") in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Declare the identity helpers `trackIdentityKey`, `lockedTrackKeys`, `trackLockKey` and `LockEdit::trackId` ("trackId = 0" means by name) in include/midigenesis/orchestration/state.h, and `assignMissingTrackIds` (returns the number of tracks given an id) in include/midigenesis/core/score.h

## Phase 3: User Story 1 - A lock protects exactly the track it was set on (P1)

**Goal**: lock checks identify tracks by identity; refusals name track and position.
**Independent Test**: `core.r6_lock_by_track_id`.

- [X] T004 [US1] Write tests/r6/locks_identity/lock_by_track_id_check.cpp: US1 AS1-AS5 through `orch::lockViolations`, the workspace service (MemoryWorkspaceStore + DocumentBridge) and `CompositionState` LockUpdate with `trackId`; asserts the refusal text `track:Lead (track 2 of 2)`, and for a locked track named `A#2` and one with a non-ASCII name the refusal still names the track and its position (fails before: position text, trackId edit)
- [X] T005 [US1] Implement the identity helpers and the id-first matching with the unique-name and stored-order fallbacks and the exempt rules (plan D1, D2) in src/orchestration/state.cpp
- [X] T006 [US1] Append ` (track <n> of <total>)` to resolvable `track:` keys in `describeLockViolations` in src/core/region_locks.cpp (plan D3)
- [X] T007 [US1] Add `LockEdit::trackId` selection and the ambiguous-name refusal (`orch.state.invalid_request`) to `applyLockEdits`, and add identity keys to the LockUpdate exempt list, in src/orchestration/state.cpp (plan D5)

## Phase 4: User Story 2 - Two tracks with the same name stay independent (P1)

**Goal**: F2-02 closed: duplicate names never freeze each other.
**Independent Test**: `core.r6_lock_duplicate_names`.

- [X] T008 [US2] Write tests/r6/locks_identity/lock_duplicate_names_check.cpp: US2 AS1-AS8 (edit of first Piano, tempo-only change, refused edit of second Piano with `ws.service.locked` naming `Piano` and `track 2 of 2` and nothing stored, unlock of the second, unlock of one of two locked, manual edit that locks the other refused, canon LEAD/LEAD tempo change, SMF export/import keeps both names with distinct ids, ambiguous-name LockEdit refused) (fails before: AS1, AS2, AS4, AS5, AS6, AS8)
- [X] T009 [US2] Add the per-track identity keys (`lockedTrackKeys` of the base and proposed scores) to the lock key sets in src/workspace/service.cpp (plan D4)
- [X] T010 [P] [US2] Add the per-track identity keys to `gestureKind` in src/workspace/document_bridge.cpp (plan D4)

## Phase 5: User Story 3 - Songs stored before the change keep their locks (P2)

**Goal**: legacy id-less songs keep every lock; imports get ids in stored order.
**Independent Test**: `core.r6_lock_id_migration`.

- [X] T011 [US3] Write tests/r6/locks_identity/lock_id_migration_check.cpp: `assignMissingTrackIds` on the id-less and duplicated-id songs (ids in stored order above every used id, locks unchanged, no-op on distinct ids), a project file without track ids imported with `readLegacy`/`importLegacy` into an in-memory workspace (distinct ids, lock on the second Piano, edits accepted/refused), and an id-less song committed to a workspace and reopened (stored-order identification; stored score unchanged) (fails before: the import repair)
- [X] T012 [US3] Implement `assignMissingTrackIds` in src/core/score.cpp ("nextId raised above every used track/note id, then each track with id 0 or an id repeated from an earlier track gets allocateId() in stored order")
- [X] T013 [US3] Call `assignMissingTrackIds` in `finish()` of src/workspace/legacy_import.cpp before the score hash (plan D6; src/midi/smf.cpp untouched)

## Phase 6: Polish and verification

- [X] T014 Re-run `cmake --preset windows-msvc`, build windows-msvc-release (below-normal, -j 8); core-release build and tests skipped in the slot (B6, the gate covers)
- [X] T015 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_lock_by_track_id|core\.r6_lock_duplicate_names|core\.r6_lock_id_migration)"` gives Total Tests: 3; then run them with `R6RX='^^(core\.r6_lock_by_track_id^|core\.r6_lock_duplicate_names^|core\.r6_lock_id_migration)'`
- [X] T016 Merge main (committed at once), rebuild, run the full Release ctest (`ctest --preset windows-msvc-release -j 8`, below-normal; existing lock tests included); rerun load-related timeouts alone
- [X] T017 Write .autonomy/evidence/MG-829/lock-identity.md (commands, exit codes, log sha256, revision) with the logs beside it
- [X] T018 Confirm `grep -c "\- \[ \]" specs/829-mg-829-locks-by-track-identity-not-track-name/checklists/*.md` prints 0 per file and send the P9 report

## Dependencies

- T001-T003 before every story; US1 (T004-T007) before US2 (T008-T010, uses the same matching) ; US3 (T011-T013) after T003, independent of US2.
- Within each story the test task comes first and must fail before the implementation tasks.

## Parallel examples

- T010 (document_bridge.cpp) in parallel with T009 (service.cpp).
- T012 (score.cpp) in parallel with T005-T007 (state.cpp) once T003 is done.

## Implementation strategy

MVP = US1 + US2 (closes F2-02); US3 completes the legacy story. One build per phase, WIP commit per phase.

## Phase 7: Convergence

- [X] T019 Update the lockViolations comment in include/midigenesis/orchestration/state.h to say locked tracks are matched by track id (MG-829 rule below it) instead of "(by name)" per plan D2 (partial)
