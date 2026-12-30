# Tasks: Undo back from a composer session's song never saves into the new song's file (MG-4465)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/save-after-undo.md, quickstart.md
**Tests**: required; each red test is seen failing on today's code first.

## Phase 1: Setup

- [X] T001 (log: MidiGenesis-tmp/t1-build-logs/t1.log, both passed) Register `backlog.mg_4465.ac01` (sessionSongUndoAsksForAPlace) and `backlog.mg_4465.ac02` (sessionSongEditsKeepTheFile) in tests/qt/CMakeLists.txt beside the `_mg4457` loop (:1026), same offscreen environment, RESOURCE_LOCK qt-offscreen, TIMEOUT 300

## Phase 2: User Story 1 - Save As, Undo, Save: the new song's file is kept (P1)

- [X] T002 [US1] (logs: t1.log; red with planted-4465-path-kept, spec-handover/4465-plants-run-2026-12-24/round-A.txt) Red test sessionSongUndoAsksForAPlace in tests/gui/test_composer_session.cpp (beside sessionFromABriefHasNoFile :347): open old.mgproj, session from a brief (offline engine), approve, Save As new.mgproj, Undo past the approval, Save: the place window opens with no suggested name; new.mgproj and old.mgproj byte for byte unchanged; rows: cancel, a third file, close; then Redo and Save asks again; a song-folder row (both modes, FR-005); a row that undoes two steps at once; the session still running after Undo and no request sent by the Undo (FR-006)
- [X] T003 [US1] (log: t1.log; the class lives in include/midigenesis/core/project.h) In src/gui/undo_history (UndoHistory) add the present position and a dropped-step counter, so a remembered position survives the byte cap; "a dropped boundary is forgotten"
- [X] T004 [US1] (log: t1.log) In src/gui/document.h/.cpp: `detachPath()` remembers `fileBoundary_` from the history position before clearing `path_`; `stepClassic` (:797) clears `path_` when a step crosses the boundary in either direction; File > Open and File > New forget the boundary; nothing sets `path_` back except Save As or Open

## Phase 3: User Story 2 - Edits inside the session's song keep its file (P1)

- [X] T005 [US2] (logs: t1.log; red with planted-4465-dropped-every-undo, round-B.txt) Red-or-green guard sessionSongEditsKeepTheFile in tests/gui/test_composer_session.cpp: after Save As new.mgproj, an edit, its Undo, its Redo and a second approval each Save into new.mgproj without a question ; a session started from the open song's plan keeps old.mgproj; a second session from a brief drops the file again (planted fault: the file dropped on every Undo)

## Phase 4: Polish

- [X] T006 [P] (log: t1.log docs.mg_4465_quickstart_text passed) docs/guides/quickstart.md, paragraph "Compose and the file of your song" (:164 and :517): the sentence of spec FR-008; new CI docs test `docs.mg_4465_quickstart_text` reads both parts (promise text, A8)
- [X] T007 (log: t1-build-logs/final-targeted.log backlog.mg_4465.ac01/ac02, backlog.mg_4457.ac01-ac03, backlog.mg_4434.ac01-ac04 passed, MG-4457's slot checks unchanged and green; final-focus.log all 348 tests of tests/gui passed, test_composer_session among them) Run `backlog.mg_4465.*`, `backlog.mg_4457.*`, `backlog.mg_4434.*` and the gui suite of the touched folder; record that MG-4457's slots are unchanged

## Dependencies

T001 first; T002 red before T003-T004; T005 after T004.

## Implementation strategy

MVP: US1 (the lost-work path). US2 guards the edits. Lands with part S on one gate.

## Phase 5: Convergence

- [X] T008 Remember the session boundary in the undo history and drop the file when Undo or Redo crosses it (src/gui/document.h:123 detachPath only clears the path today), never giving it back by itself, per FR-001, FR-002, FR-007 (missing) (written before the build; in the tree at 755f93ebdc: src/gui/document.cpp:815-845, :558-559, :885; backlog.mg_4465.ac01 and ac02 Passed in gate 5, run 20261225T090138Z)
- [X] T009 Add and register backlog.mg_4465.ac01 (sessionSongUndoAsksForAPlace) for both the classic file and the song folder, with the three endings, no file written but the chosen one and the session left running, per US1, FR-004, FR-005, FR-006, SC-001 (missing) (registered and Passed in gate 5, run 20261225T090138Z; what the test does not yet cover, the window's own Save and two of the three endings, is T013 below)
- [X] T010 Add and register backlog.mg_4465.ac02 (sessionSongEditsKeepTheFile): edit, Undo, Redo and a second approval keep the file, per FR-003, SC-002 (missing) (registered and Passed in gate 5, run 20261225T090138Z)
- [X] T011 Add the FR-008 sentence to both parts of docs/guides/quickstart.md and the docs check docs.mg_4465_quickstart_text, per FR-008 (missing) (docs.mg_4465_quickstart_text Passed in windows-ci run 51773044665, test job, at c7c7887b3e)

## Phase 6: Outside converge (2026-12-25, outside reader, research; 76397bbd15): GAPS

- [X] T013 (2026-12-30: gate run 20261230T071838Z at 28eb1d3d34, test-product.log: test_composer_session and backlog.mg_4465.ac01, ac02 Passed; the window part is in sessionSongUndoAsksForAPlace) [US1] Extend sessionSongUndoAsksForAPlace through the main window's File > Save with a stubbed file dialog: the place window opens, its suggested name is neither old.mgproj nor new.mgproj, cancel writes nothing, close at the window leaves both files unchanged and the journal holds the shown song (FR-002, SC-001)
- [X] T014 (2026-12-30: same gate run, test_composer_session Passed; the count is taken from the stand-in's requests and from the session's booked calls) [US1] In the same test, assert the offline engine's request count is unchanged by Undo and Redo (FR-006)
