# Tasks: Undo back from a composer session's song never saves into the new song's file (MG-4465)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/save-after-undo.md, quickstart.md
**Tests**: required; each red test is seen failing on today's code first.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_4465.ac01` (sessionSongUndoAsksForAPlace) and `backlog.mg_4465.ac02` (sessionSongEditsKeepTheFile) in tests/qt/CMakeLists.txt beside the `_mg4457` loop (:1026), same offscreen environment, RESOURCE_LOCK qt-offscreen, TIMEOUT 300

## Phase 2: User Story 1 - Save As, Undo, Save: the new song's file is kept (P1)

- [ ] T002 [US1] Red test sessionSongUndoAsksForAPlace in tests/gui/test_composer_session.cpp (beside sessionFromABriefHasNoFile :347): open old.mgproj, session from a brief (offline engine), approve, Save As new.mgproj, Undo past the approval, Save: the place window opens with no suggested name; new.mgproj and old.mgproj byte for byte unchanged; rows: cancel, a third file, close; then Redo and Save asks again; a song-folder row (both modes, FR-005); a row that undoes two steps at once; the session still running after Undo and no request sent by the Undo (FR-006)
- [ ] T003 [US1] In src/gui/undo_history (UndoHistory) add the present position and a dropped-step counter, so a remembered position survives the byte cap; "a dropped boundary is forgotten"
- [ ] T004 [US1] In src/gui/document.h/.cpp: `detachPath()` remembers `fileBoundary_` from the history position before clearing `path_`; `stepClassic` (:797) clears `path_` when a step crosses the boundary in either direction; File > Open and File > New forget the boundary; nothing sets `path_` back except Save As or Open

## Phase 3: User Story 2 - Edits inside the session's song keep its file (P1)

- [ ] T005 [US2] Red-or-green guard sessionSongEditsKeepTheFile in tests/gui/test_composer_session.cpp: after Save As new.mgproj, an edit, its Undo, its Redo and a second approval each Save into new.mgproj without a question ; a session started from the open song's plan keeps old.mgproj; a second session from a brief drops the file again (planted fault: the file dropped on every Undo)

## Phase 4: Polish

- [ ] T006 [P] docs/guides/quickstart.md "Where your song is" (both parts): a composer session's song keeps its own file only while it is shown; after Undo past it Save asks (promise text, A8, test backlog.mg_4465.ac01)
- [ ] T007 Run `backlog.mg_4465.*`, `backlog.mg_4457.*`, `backlog.mg_4434.*` and the gui suite of the touched folder; record that MG-4457's slots are unchanged

## Dependencies

T001 first; T002 red before T003-T004; T005 after T004.

## Implementation strategy

MVP: US1 (the lost-work path). US2 guards the edits. Lands with part S on one gate.
