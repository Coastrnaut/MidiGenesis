# Tasks: A lock holds in a classic song as it does in a song folder

**Input**: Design documents from `specs/3931-mg-3931-classic-song-lock-check/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/lock-rule.md

**Tests**: asked for by the spec (SC-001 to SC-004, planted faults)

## Phase 1: Setup

- [X] T001 Register `core.lock_rule` in tests/workspace/CMakeLists.txt (the file list of tests/gui is read by CMake itself)

## Phase 2: Foundational (blocks all stories)

- [X] T002 Write include/midigenesis/workspace/lock_rule.h and src/workspace/lock_rule.cpp: `LockDelta`, `LockStep`, `ListeningAids`, `checkLockRule`, `checkPersonEdit`, `checkPersonApproval`; move `lockKeys` and `withLockMarksOf` there from src/workspace/service.cpp; a song without any lock is answered before notes are compared (research.md D6)
- [X] T003 Use it in `prepare` in src/workspace/service.cpp and in `gestureKind` in src/workspace/document_bridge.cpp; codes and texts stay the same
- [X] T004 Write tests/core_standalone/lock_rule_check.cpp: each row of the contract's answer table; for each kind of lock the same answer from `checkPersonEdit` and from `WorkspaceService::commit`; listening aids Strict and Allowed; the edge cases of the spec: unreadable region locks, two sections of one name, a controller, tempo and key that sound in locked bars

## Phase 3: User Story 1 - No edit changes locked music in a classic song (P1) - MVP

**Goal**: the nine ways to edit of FR-001 are refused where a lock stands

**Independent test**: the table in tests/gui/test_classic_lock_rule.cpp

- [X] T005 [US1] Check in `StudioDocument::apply` and `setComposition` (now returns bool) in src/gui/document.h and src/gui/document.cpp; the classic song passes `ListeningAids::Allowed`
- [X] T006 [US1] Write the table of nine ways by five kinds of lock in tests/gui/test_classic_lock_rule.cpp, each in a classic song and in a song folder with autosave delay 0: same code, lock named, song, undo steps and saved project file unchanged (SC-001); the planted half replays each edit on a plain copy and shows that it does change the locked music without the check (SC-003)
- [X] T007 [US1] In the same file: a song without locks gives, for each way, the file of the same edit on a plain copy (SC-004)
- [X] T008 [US1] In the same file: a note moved in bar 5, a region lock on bar 5, undo in the passage refused; plain Undo twice and Redo as before

## Phase 4: User Story 2 - An approved AI change cannot replace locked music (P1)

**Goal**: approval uses the rule

**Independent test**: approve a prepared song that differs in a locked track

- [X] T009 [US2] Check in the classic branch of `StudioDocument::approve` in src/gui/document.cpp
- [X] T010 [US2] Tests in tests/gui/test_classic_lock_rule.cpp: a result that changes a locked track, one that also clears the lock, one that leaves it alone, in both forms; and in tests/gui/test_composer_session.cpp a session started from a brief over a classic song with a locked Lead track, whose change is refused

## Phase 5: User Story 3 - Locks can still be set, cleared and undone (P1)

**Goal**: nothing that was right is refused

**Independent test**: lock-only steps, going back, loading and comparing over a locked song

- [X] T011 [US3] Give `loadSong` its own unchecked step and add `loadForComparisonWithoutLockCheck` with `CompareLoadKey` in src/gui/document.h and src/gui/document.cpp; use it in src/gui/timeline_compare_panel.cpp
- [X] T012 [US3] Tests in tests/gui/test_classic_lock_rule.cpp: lock and unlock each kind alone; unlock and change in one step refused in both forms; mute, solo and group of a locked track; `loadSong`, `load` and `recover` over a locked song; two songs with different locks compared; a scan of src/ finds the comparison load in no other file, and no other type can make its key

## Phase 6: User Story 4 - One answer to a tempo or key change (P2)

**Goal**: refused at once, or asked, never both

**Independent test**: tempo over a region lock and over a locked track

- [X] T013 [US4] Put the rule before the question in `StudioDocument::apply` for both forms in src/gui/document.cpp
- [X] T014 [US4] Change tests/gui/test_tempo_key_lock_warning.cpp: a locked section and a region are refused with no question; a locked track is asked, Cancel and Change anyway work as before; add the song folder
- [X] T015 [P] [US4] Write specs/2213-mg-2213-rs-012-residual-no-lock-warning-on-tempo-or-key-edits-in-src/amendments/001.md: what this feature replaces

## Phase 7: Polish

- [X] T016 Build the targets, run the tests of quickstart.md and the studio tests that edit locked songs; mend tests that relied on the missing check only where the spec says the edit is refused
- [X] T017 Planted faults by hand (check out of `apply`, out of `approve`, comparison through the check, passage undo as plain Undo): note the failing test names in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3931-results.md (result: 6 of 6 tests of quickstart.md passed, planted faults caught: 3931a by refusedWithoutAQuestion, everyWayAgainstEveryLock, undoInPassage and more; 3931b by everyWayAgainstEveryLock, approval; 3931c by comparingSongsWithDifferentLocks; 3931d by undoInPassage; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3931-results.md)

## Dependencies

T001, T002 → T003 → T004. T002 → T005 → T006..T008. T005 → T009 → T010. T005 → T011 → T012. T005 → T013 → T014. T016 and T017 last.

## Parallel example

T015 can be done beside any code task. The other tasks share src/gui/document.cpp or one test file and go in order.

## Implementation strategy

First T001 to T008: the edits, which is the largest loss. T011 must land in the same commit series as T005, because
loading and comparing would otherwise be refused in between.
