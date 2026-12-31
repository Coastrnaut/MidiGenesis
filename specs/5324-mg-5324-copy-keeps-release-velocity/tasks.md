---
description: "Task list for MG-5324: copy, paste and duplicate keep a note's release velocity"
---

# Tasks: Copy, paste and duplicate keep a note's release velocity

**Input**: `specs/5324-mg-5324-copy-keeps-release-velocity/` (spec.md, plan.md, research.md, data-model.md, contracts/copied-notes.md, quickstart.md)

**Tests**: required and first. The commit with the tests stands before the commit with the repair, so the red can be seen at the
test commit. Only T009 comes with the repair: it names the new field, so it cannot compile before.

**Boxes**: this branch does not build. A box is ticked only from a build or test log, with its path (tick rule of 2026-12-26).

## Phase 1: Setup

None: both test programs exist.

## Phase 2: Foundational

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.release_velocity_round_trip no. 724 Passed) In `tests/core_standalone/release_velocity_check.cpp`, write a helper that runs one or more edits on a made-up song (notes with 20, 110 and none) and checks the new notes, the exported note-offs, saving and opening, and the undo of every step

## Phase 3: User Story 1 - a copied note ends like its original (P1)

**Goal**: FR-001, FR-002, FR-003. **Independent test**: `core.release_velocity_round_trip`

- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.release_velocity_round_trip no. 724 Passed) Test first, in `tests/core_standalone/release_velocity_check.cpp`: duplicate; a duplicate of the duplicate; paste in the modes merge, replace and insert; copy, delete and paste (SC-001)
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.release_velocity_round_trip no. 724 Passed) Test first, same file: paste into a track of another song, and duplicate of a section (SC-001). The section duplicate is right today and stays so
- [x] T004 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_layered_roll_clipboard no. 1877 Passed) Test first, in `tests/gui/test_layered_roll_clipboard.cpp`: the same through the keys Ctrl+D, Ctrl+C and Ctrl+V, and Delete between copy and paste, with undo

## Phase 4: User Story 2 - the exported file carries it (P1)

**Goal**: FR-004. **Independent test**: the helper of T001 in every case of T002 and T003

- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.release_velocity_round_trip no. 724 Passed) In the helper of T001, read the note-offs of the exported song (20, 110 and 64) and the values after saving and opening (SC-002)

## Phase 5: User Story 3 - nothing else changes (P1)

**Goal**: FR-005, FR-006, FR-007, FR-008. **Independent test**: `core.release_velocity_round_trip`

- [x] T006 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.release_velocity_round_trip no. 724 Passed) Test first, in `tests/core_standalone/release_velocity_check.cpp`: a copy of notes without a value has none and is stored with eight values; copied content made without the new field gives none; a locked track refuses with `pianoroll.track_locked` and the song is unchanged; each undo gives the stored song back byte for byte (SC-003)

## Phase 6: The repair

- [x] T007 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.release_velocity_round_trip no. 724, test_layered_roll_clipboard no. 1877 Passed) Add `releaseVelocity` (0 when not given) as the last field of `ClipNote` in `include/midigenesis/pianoroll/clipboard.h` and of `NewNote` in `include/midigenesis/pianoroll/edit.h`; fill it in `copyNotes`, pass it on in `pasteEdit` (`src/pianoroll/clipboard.cpp`) and write it in `addCreations` (`src/pianoroll/edit.cpp`)
- [x] T008 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.release_velocity_round_trip no. 724 Passed) In `validateCreate` (`src/pianoroll/edit.cpp`), "outside 0 to 127 the edit is refused" with `pianoroll.create_out_of_range` (FR-006)
- [x] T009 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.release_velocity_round_trip no. 724 Passed) Test of T008 in `tests/core_standalone/release_velocity_check.cpp`: -1 and 128 are refused and the song is unchanged; 1 and 127 are accepted

## Phase 7: Polish

- [x] T010 [P] (a text; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g17-replay-velocity.md, sha256 b9d4d42196, read at a66c562be0; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Write `specs/3556-mg-3556-release-velocity-kept/amendments/001.md` (FR-009)
- [x] T011 (a reading; independent reader: met, "read by me", C:/GIT/MidiGenesis-tmp/closeout/reads-g17-replay-velocity.md, sha256 b9d4d42196, read at a66c562be0; the same answer of the owner) Read the diff: no golden song, stored hash or user-visible text changes (FR-008)
- [ ] T012 Build and run the tests of quickstart.md: the tests of T002 and T004 are red on the test commit ba602ff559 and green at the tip (SC-004). Whoever builds the branch does this

## Dependencies

T001 → T002, T003, T005, T006. T004 is independent (another file). All tests except T009 before T007. T008 → T009. T012 last.

## Implementation strategy

One repair serves all stories, so they are delivered together: first the tests, then T007 and T008.
