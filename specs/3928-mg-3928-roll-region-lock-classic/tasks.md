# Tasks: Roll edits in a classic song are refused inside a region lock, with the lock named (MG-3928)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/refusal.md, quickstart.md
**Tests**: requested (AC-1..AC-3), Qt Test offscreen with a timeout.

## Phase 1: Setup

- [x] T001 Keep the probe tests/gui/test_roll_region_lock.cpp (matrix rig: Region locks panel lock, eight edits, .mgproj read back, song-folder head) as the feature's test file

## Phase 2: Foundational

- [x] T002 In src/pianoroll/edit.cpp make roll::applyEdit apply the validated edit to a copy, refuse with "pianoroll.region_locked" ("the edit would change locked material: <describeLockViolations>; nothing was changed") when regionLockViolations(before, copy) is not empty, and only then replace the song
- [x] T003 [P] List pianoroll.region_locked in the error comment of include/midigenesis/pianoroll/edit.h
- [x] T004 [P] In src/cli/studio/studio_edit.cpp mapRollError map pianoroll.region_locked to ws.service.locked like track_locked and note_locked

## Phase 3: User Story 1 - A region lock holds on the roll in a classic song (P1)

**Independent test**: backlog.mg_3928.ac01

- [x] T005 [US1] Split the matrix slot in tests/gui/test_roll_region_lock.cpp into rollEditsHonourRegionLocksClassic (24 classic cases per contracts/refusal.md: refused cases unchanged on screen and in the saved .mgproj with region:rl1 and the reason named, allowed cases saved)

## Phase 4: User Story 2 - Song folders keep their behaviour (P1)

**Independent test**: backlog.mg_3928.ac02

- [x] T006 [US2] Slot rollEditsHonourRegionLocksSongFolder in tests/gui/test_roll_region_lock.cpp (the same 24 cases, head version after flushAutosave)

## Phase 5: User Story 3 - The check is shown to matter (P2)

**Independent test**: backlog.mg_3928.ac03_planted

- [x] T007 [US3] Slot rollEditsHonourRegionLocksPlanted in tests/gui/test_roll_region_lock.cpp, on the core function (a later document-level check must not hide it): a test-only recording roll::EditSink keeps each edit the roll submits and passes it on; each protected edit is replayed on roll::applyEdit (must answer pianoroll.region_locked naming region:rl1, song unchanged) and, planted, on a copy with metadata["locks.regions"] taken out and put back (the check removed), which must break the lock for at least one edit

## Phase 6: Polish

- [x] T008 Register backlog.mg_3928.ac01, ac02 and ac03_planted in tests/qt/CMakeLists.txt (RESOURCE_LOCK qt-offscreen, TIMEOUT 600) and the glob test test_roll_region_lock with TIMEOUT 900; reconfigure
- [x] T009 Build mg_studio_tests and mg_core_tests through the token and run "^(backlog\.mg_3928\.|test_roll_region_lock|test_region_lock|test_layered_roll|pianoroll|cli\.studio)" plus governance.(interface_index|r6_test_honesty)

## Dependencies

T002 before T005-T007; T003, T004 parallel with T002; T008 after T005-T007; T009 last.

## Implementation strategy

MVP: T002 + T005 (classic songs refuse). Then the song-folder and planted checks.

## Phase 7: Convergence

- [ ] T010 Add slot regionLockRefusedByStudioEdit to tests/cli/studio/edit/test_r6_studio_edit.cpp: import a song, `studio lock add --kind region --start-bar 0 --end-bar 1 --reason ...`, then `studio edit apply` transposing a note of bar 1 exits 7 with ws.service.locked, the message names pianoroll.region_locked, rl1 and the reason, and the database bytes are unchanged; register it as backlog.mg_3928.ac04_cli per FR-005 (partial)
- [ ] T011 In tests/gui/test_roll_region_lock.cpp require for every refused case region:rl1, the reason "groove approved" and, for the time and edit locks, the kind ("time lock" / "edit lock") per FR-002, US1/AC2, US1/AC3 (partial)
- [ ] T012 In tests/gui/test_roll_region_lock.cpp check that a refused classic edit adds no undo step (undo state the same before and after) per FR-003 (partial)
- [x] T013 Correct SC-001's counts to 18 refused and 6 allowed (3 locks x 8 edits as contracts/refusal.md) in amendments/001.md, named in the spec, per SC-001 (partial). Done in spec.md SC-001 itself: the feature has no gate yet, so no amendment file is needed
