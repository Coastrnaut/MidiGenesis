---
description: "Task list for MG-5334: a locked track is named as the reason, with the step that unlocks it"
---

# Tasks: A locked track is named as the reason, with the step that unlocks it

**Input**: `specs/5334-mg-5334-locked-track-named/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - The active track is locked (P1, MVP)

**Goal**: the lock and the step that removes it are told. **Independent test**: a click in the studio window. No setup or foundation is needed.

- [x] T001 [US1] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, core.pianoroll_focus no. 5614 Passed) Click with a locked active track in `tests/core_standalone/pianoroll_focus_check.cpp` (FR-001); red at the commit of the tests (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T002 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_composer_accessibility_ext no. 1801, backlog.mg_5334.ac01_next_step no. 2504 Passed) Slot lockedTrackNextStep in `tests/gui/test_composer_accessibility_ext.cpp`, registered as backlog.mg_5334.ac01_next_step in `tests/qt/CMakeLists.txt` (FR-001, FR-003, FR-005)
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.pianoroll_focus no. 5589, backlog.mg_5334.ac01_next_step no. 2504 Passed) Name the lock for an empty scope in `src/pianoroll/gesture.cpp` (FR-001)

- [x] T011 [US1] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 5614 and 1813 Passed) Keys, duplicate, typed velocity and quantize with a locked active track in `tests/core_standalone/pianoroll_focus_check.cpp` and `tests/gui/test_composer_accessibility_ext.cpp` (FR-006); red at the commit "MG-5334 mend test" (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T012 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.pianoroll_focus no. 5589, test_composer_accessibility_ext no. 1801 Passed) One refusal for an empty selection in `src/pianoroll/gesture.cpp`, used by `src/gui/pianoroll_raster.cpp` and `src/gui/pianoroll_edit.cpp` (FR-006)

## Phase 2: User Story 2 - Several tracks are chosen (P1)

**Goal**: the lock of a chosen track is told. **Independent test**: core.pianoroll_multiedit.

- [x] T004 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.pianoroll_multiedit no. 5590 Passed) Click on a chosen locked track, on one that wasn't chosen, and with no editable track in `tests/core_standalone/pianoroll_multiedit_check.cpp` (FR-002)
- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.pianoroll_multiedit no. 5590 Passed) Look for a chosen locked track first in `src/pianoroll/gesture.cpp` (FR-002)

## Phase 3: User Story 3 - Direct edits (P2)

**Goal**: one code for the lock. **Independent test**: the core checks of the roll and test_layered_roll_move.

- [x] T006 [P] [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.pianoroll_focus no. 5589, core.pianoroll_create no. 5598, core.pianoroll_expression no. 5602 Passed) Direct move, new note and controller edit on a locked track in `tests/core_standalone/pianoroll_focus_check.cpp`, `pianoroll_create_check.cpp` and `pianoroll_expression_check.cpp` (FR-004, FR-005)
- [x] T007 [P] [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_layered_roll_move no. 1886 Passed) Ask for the code in the locked case of `tests/gui/test_layered_roll_move.cpp` (FR-004, FR-005)
- [x] T008 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.pianoroll_focus no. 5589, core.pianoroll_create no. 5598, core.pianoroll_expression no. 5602, test_layered_roll_move no. 1886 Passed) Ask for the lock before the scope in `src/pianoroll/edit.cpp` and `src/pianoroll/expression.cpp` (FR-004)

## Phase 4: Polish

- [x] T009 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: gesture.h:36, :105) Name the code in the comments of `include/midigenesis/pianoroll/gesture.h`
- [x] T010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.pianoroll_focus no. 5589, core.pianoroll_multiedit no. 5590, core.pianoroll_create no. 5598, core.pianoroll_expression no. 5602, test_composer_accessibility_ext no. 1801, test_layered_roll_move no. 1886, backlog.mg_5334.ac01_next_step no. 2504 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001, T002, T004, T006, T007 first (red), then T003, T005, T008, T009; T011 before T012; T010 last. T002, T006 and T007 can be written in parallel.
