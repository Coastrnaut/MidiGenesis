# Tasks: Save after Compose never writes over the old song's file

**Input**: Design documents from `specs/4457-mg-4457-save-place-after-compose/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/file-of-the-song-shown.md

**Tests**: asked for by the task; they go the person's way (menu, close, question, file window), offscreen, offline.

A box is ticked only after the code was built and its tests ran.

## Phase 1: Setup

None: no new file in the build, no new tool.

## Phase 2: Foundational (the rule in the document)

- [x] T001 `loadSong` outside a song folder and `stepClassic` to another song empty `path_` before `changed` is sent, in src/gui/document.cpp; the comment (gate 4c review 2026-12-25: src/gui/document.cpp:611 and :803 clear path_ (merge 579a79c29d); backlog.mg_4457.ac01, ac02 and ac03 passed in gate 4c)
  of `detachPath` in src/gui/document.h; the four `detachPath()` calls behind `replaceSong` go from src/gui/mainwindow.cpp

## Phase 3: User Story 1 - My old song keeps its file (P1)

**Goal**: Save never writes the composed song over the old file. **Independent test**: slot composedSongAsksForAPlace.

- [x] T002 [US1] Slots composedSongAsksForAPlace (Save, closing, File > New; the file window suggests no name) and composedSongWithoutAPlace in (gate 4c review 2026-12-25: slots at tests/gui/test_save_keeps_the_song.cpp:407 and :424; backlog.mg_4457.ac01, ac02 and ac03 passed in gate 4c)
  tests/gui/test_save_keeps_the_song.cpp
- [x] T003 [US1] The file is dropped at the first approval of a session from a brief, in src/gui/composer_session.h and src/gui/composer_session.cpp (gate 4c review 2026-12-25: src/gui/composer_session.cpp:875 detaches the path at the first approval; backlog.mg_4457.ac01, ac02 and ac03 passed in gate 4c)
- [x] T004 [US1] Slot sessionFromABriefHasNoFile in tests/gui/test_composer_session.cpp: refused approval keeps the file, first approval drops it, a session (gate 4c review 2026-12-25: tests/gui/test_composer_session.cpp:380; backlog.mg_4457.ac01, ac02 and ac03 passed in gate 4c)
  from the plan keeps it

## Phase 4: User Story 2 - Going back is safe too (P1)

**Goal**: Undo and Redo to another song never lead to a silent write. **Independent test**: slot undoneComposeAsksForAPlace.

- [x] T005 [US2] Slot undoneComposeAsksForAPlace in tests/gui/test_save_keeps_the_song.cpp (gate 4c review 2026-12-25: test_save_keeps_the_song.cpp:436; backlog.mg_4457.ac01, ac02 and ac03 passed in gate 4c)

## Phase 5: User Story 3 - Edits and song folders are as before (P2)

**Goal**: no new question for edits. **Independent test**: slot editsKeepTheFile.

- [x] T006 [US3] Slots editsKeepTheFile and failedComposeKeepsTheFile in tests/gui/test_save_keeps_the_song.cpp; the song folder is covered by (gate 4c review 2026-12-25: test_save_keeps_the_song.cpp:462 and :482; backlog.mg_4457.ac01, ac02 and ac03 passed in gate 4c)
  tests/gui/test_song_not_replaced.cpp (fiveCommandsWithoutLocks)

## Phase 6: Guide and proof

- [x] T007 docs/guides/quickstart.md, both parts: Save asks for a place after Compose, and after Undo back to the song before it (gate 4c review 2026-12-25: docs/guides/quickstart.md:164 and :517)
- [x] T008 Tests backlog.mg_4457.ac01 to ac03 in tests/qt/CMakeLists.txt (gate 4c review 2026-12-25: tests/qt/CMakeLists.txt:1033-1043; backlog.mg_4457.ac01, ac02 and ac03 passed in gate 4c)
- [ ] T009 Build, run the tests of quickstart.md, run the planted faults planted-4457-compose.patch, planted-4457-undo.patch and planted-4457-session.patch (each must fail its slot), then
  specs/4457-mg-4457-save-place-after-compose/converge.md

## Dependencies

T001 before T002, T005 and T006 can pass; T003 before T004. T007 and T008 stand alone. US1 alone is a useful first step.
Parallel: T002, T005 and T006 are one file; T004, T007 and T008 can go beside them.

## Phase 7: Convergence

- [ ] T010 Run planted-4457-compose.patch, planted-4457-undo.patch and planted-4457-session.patch (C:/GIT/MidiGenesis-tmp/spec-handover/) on a scratch build, record that each turns its backlog.mg_4457 slot red (test name and failing line) and revert, per SC-001, SC-002, T009 (partial)

## Gate 4c review (2026-12-25)

- T009 and T010 stay open: the three planted faults have patches but no recorded red run; converge (2026-12-25) appended T010.
