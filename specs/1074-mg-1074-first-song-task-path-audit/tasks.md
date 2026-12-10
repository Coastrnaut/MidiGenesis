# Tasks: First-song task path audit (MG-1074)

**Input**: `specs/1074-mg-1074-first-song-task-path-audit/` (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: requested (Constitution V, test-first); tests are written before the code they check.

**Gate for implementation**: Phase 1 starts only after origin/round8/mg-1072-1103-variants (bca728cf7, MG-1072
converged) is merged into this branch, so the Professional before-list includes MG-1072's surface.

## Phase 1: Setup

- [X] T001 Merge origin/round8/mg-1072-1103-variants (bca728cf7) into round8/mg-1074-1077-taskpaths in one committed merge; rebuild with the agent-ninja-release preset (build token) and save the log as build/logs/r8-build-1074a.log
- [X] T002 Record the Professional before-list (sorted object names of every named QAction, every QDockWidget and every "objectName<TAB>shortcut" pair of the Studio 2.0 window at the Professional level) into tests/fixtures/r8/mg1074/professional_surface_before.txt with a temporary recording mode of tests/gui/test_first_song_task_path.cpp (`MG1074_RECORD_SURFACE=<path>`), BEFORE any product code change

## Phase 2: Foundational

- [X] T003 Add a Qt-free check block to tests/core_standalone/shell_simple_check.cpp for `FirstSongFlow::exportAvailable()` (true only in Created and Listened, including after playbackUnavailable; false in Empty, Ready, Creating, Failed, Cancelled) and for `keyboardGuide` returning steps describe, create, export, save, help with the export text "Then Tab to Export MIDI and press Space to write a MIDI file; listening is optional." and no key; existing next()/statusText() expectations unchanged (fails before T004)
- [X] T004 Implement `FirstSongFlow::exportAvailable()` and the export guide step in include/midigenesis/shell/simple.h and src/shell/simple.cpp (Qt-free; `next()` and `statusText()` byte-identical)

## Phase 3: User Story 1 - Compose, listen and export without leaving Compose (P1)

**Goal**: Export MIDI on the Compose page through the existing production writer.
**Independent test**: `test_first_song_task_path` drives describe -> Ctrl+Enter -> wait (<=120 s) -> Tab to Export MIDI -> Space with an injected folder; the exported song file parses and its notes equal the song's.

- [X] T005 [US1] Write tests/gui/test_first_song_task_path.cpp (offscreen, key events only, pointer-event filter count 0, outbound request count 0): page route export of a never-played song (FR-001/002/009), export after Listened (scenario 3), repeat export into the same folder refused with files byte-identical (scenario 4), cancelled folder writes nothing (scenario 5), failed job offers no export (edge case), export into a missing folder refused with nothing written and the song intact (edge case, writer refusal production.no_parent), window started with fresh settings and no provider profile (FR-004), song/revision/locks unchanged after export (FR-002)
- [X] T006 [US1] Register test_first_song_task_path in tests/qt/CMakeLists.txt with RUN_SERIAL TRUE and TIMEOUT 300 (the tests/gui glob adds the target)
- [X] T007 [US1] Add `exportButton()` (objectName `simpleExportMidi`, text and accessible name "Export MIDI", visible iff `flow().exportAvailable()`, Tab order right after next/alternative), `setExportFolderProvider(std::function<QString()>)` (empty = cancelled), `exportMidi()` and the `simpleExportState` status label to src/gui/simple_compose_page.h/.cpp; `exportMidi()` calls `MainWindow::exportProductionMidiTo(folder, title)` and shows exactly the three contract messages (file name only, no path)
- [X] T008 [US1] Show the export guide sentence through the existing refreshGuide path in src/gui/simple_compose_page.cpp (no new global shortcut); add the page-scoped key `compose.export` (default Alt+X, scope `page:composePage`) and `MainWindow::setExportFolderProvider` used by File > Export production MIDI and Export bundle when set (src/gui/mainwindow.h/.cpp)

## Phase 4: User Story 2 - Written inventory (P2)

**Goal**: One inventory of the four first-song paths with dispositions.
**Independent test**: the test reads tests/fixtures/r8/mg1074/task_paths.json and compares the simple_compose counts with the measured page and menu routes.

- [X] T009 [US2] Write specs/1074-mg-1074-first-song-task-path-audit/task-path-inventory.md: paths start_screen, quick_start_wizard, simple_compose, level_switch; numbered steps with action, control/key, required/optional, disposition (kept | merged | removed), reason and replacement (required when merged/removed)
- [X] T010 [US2] Write tests/fixtures/r8/mg1074/task_paths.json (per path `before` and `after` required interaction counts; simple_compose before = menu route, after = page route) and make test_first_song_task_path compare the measured counts with it

## Phase 5: User Story 3 - Redundant steps removed, professional controls kept (P2)

**Goal**: removals only where the inventory says "removed"; Professional surface is a superset.
**Independent test**: the superset check against professional_surface_before.txt and SC-002.

- [X] T011 [US3] Add the Professional superset check to tests/gui/test_first_song_task_path.cpp (current list must contain every line of tests/fixtures/r8/mg1074/professional_surface_before.txt) and the SC-002 check (page route interactions <= menu route interactions)
- [X] T012 [US3] Apply each inventory "removed"/"merged" disposition in src/gui/quick_start_wizard.cpp, src/gui/level_presenter.cpp or src/gui/studio_shell.cpp only where the inventory names it (an empty list leaves these files untouched; record the outcome in the inventory)

## Phase 6: User Story 4 - Honest task log (P3)

**Goal**: JSON log `midigenesis.first_song_task/1` at `MG_FIRST_SONG_REPORT`.
**Independent test**: the test parses its own log and checks every field, pointer 0, human fields "not evaluated".

- [X] T013 [US4] Write the task log from tests/gui/test_first_song_task_path.cpp per contracts/task-log.md (routes page and menu with per-step interactions and measured elapsed_ms, completed, friction kinds refusal/unexpected_dialog/focus_lost; export file name, sha256, notes, parsed, notes_match_song; human task_time/confusion/friction "not evaluated") and re-read it to assert every field

## Phase 7: Polish & evidence

- [X] T014 Build (token) and run the targeted tests `^(core\.shell_simple|test_first_song_task_path|test_simple_mode|test_first_run_accessibility|test_keyboard_journey|test_shell_parity)$` plus `^(governance|docs)\.` with MG_FIRST_SONG_REPORT=build/logs/mg1074-first-song.json; save ctest output as build/logs/r8-ct-1074.log; fix any test that compared the full keyboard guide text
- [X] T015 Run task_success_harness smoke (`usability.task_success_smoke`) to show the MG-553 journeys are unchanged; append to build/logs/r8-ct-1074.log

## Dependencies

- T001 -> T002 -> (T003 -> T004) -> T005..T008 (US1) -> T009..T010 (US2) -> T011..T012 (US3) -> T013 (US4) -> T014..T015.
- US2/US3/US4 extend the US1 test file, so they run after US1.

## Parallel opportunities

- T003 (core test) and T005 (GUI test) touch different files and can be written together after T002.
- T009 (inventory document) can be drafted in parallel with T007.

## Implementation strategy

MVP = Phase 1-3 (Export MIDI on the page with its test). Then inventory, superset and log.

## Phase 8: Convergence

- [ ] T016 Compare the exported file with the song on pitch, onset, duration and channel (not pitch and onset only) in tests/gui/test_first_song_task_path.cpp `noteKeys` per FR-009 (partial)
- [ ] T017 Assert in tests/gui/test_first_song_task_path.cpp that the export leaves track/chord/note locks and the selection unchanged per FR-002 (partial)
