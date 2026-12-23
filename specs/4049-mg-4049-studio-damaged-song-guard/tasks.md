# Tasks: Studio damaged-song guard (MG-4049)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/damaged-song-open.md, quickstart.md
**Tests**: requested (FR-008: person's-way studio test first, planted fault). No build on this branch until the lead assigns one.

## Phase 1: Setup

- [X] T001 Confirm the fault at the cited lines (research R1) and that `integrityProblems` is not used in src/gui (`git grep integrityProblems -- src/gui`)

## Phase 2: Tests first (the person's way)

- [X] T002 Write tests/gui/test_mg4049_damaged_song_guard.cpp: a helper makes a song folder in a QTemporaryDir (SqliteWorkspaceStore + WorkspaceService::create, 3 committed versions), closes it, and flips one byte of a chosen version's stored music through its own QSqlDatabase connection (as tests/workspace_qt/test_fault_corruption.cpp:466-480); a second helper reads the database file's bytes
- [X] T003 [US1] Slot `damagedOlderVersion`: damage the oldest version; MainWindow offscreen with `Options::workspaceDir`; assert `workspaceReadOnly()`, the status bar contains "the song file is damaged", exactly 1 notice containing "The song file is damaged", "Restore Backup as New Workspace" and "Save Recovery Copy"; `apply()` an edit returns false with `lastErrorCode()` "ws.health.corrupt" and the message "Not stored: the song file is damaged"; close the window; the database bytes equal the bytes before the open
- [X] T004 [US1] In the same slot: Save Recovery Copy into a second temporary folder writes one .mgproj there and the song folder's files are unchanged
- [X] T005 [US2] Slot `damagedNewestReadOnly`: damage the newest version; the window opens read-only, shows the score of the version before it, the notice says "The newest version is damaged; showing version"; bytes unchanged
- [X] T006 [US3] Slot `intactSongSaves`: an undamaged folder opens writable, no damage notice, `songDamage().checkedOffWindowThread` is true, one edit is stored as one new version (history count + 1)
- [X] T007 Register backlog.mg4049.ac01_damaged_older_version, ac02_damaged_newest_read_only and ac03_intact_song_saves in tests/qt/CMakeLists.txt (mg_studio_tests test_mg4049_damaged_song_guard <slot>, offscreen environment)

## Phase 3: User Story 1 (P1)

- [X] T008 [US1] Add the SongDamage struct (problems, checkRan, shownRevision, damagedNewest, checkedOffWindowThread) and `const SongDamage& songDamage() const` to src/gui/document.h; member `damage_`
- [X] T009 [US1] Add private `SongDamage checkSongFile(const std::string& dbPath, const ws::OpenObserver& observer)` to src/gui/document.cpp: when the file exists, run a read-only `SqliteWorkspaceStore::open` plus `integrityProblems()` inside a std::async task; while not ready, call the observer with OpenPhase::Database (or `QCoreApplication::processEvents()` without one) every 20 ms; a failed open or report is one problem with its error text and `checkRan = false`
- [X] T010 [US1] Call it in `attachImpl` after the lock is taken and before the writable store opens: on any problem release the lock and continue as `forceReadOnly` (one call line and one branch)
- [X] T011 [US1] Add private `std::optional<Error> damageRefusal() const` and use it as the first line of `commitEdit`: code "ws.health.corrupt", message "Not stored: the song file is damaged (<first problem>). Nothing is stored into it."
- [X] T012 [US1] Add `MainWindow::announceSongDamage()` in src/gui/mainwindow.cpp/.h: status "Song workspace opened read-only: the song file is damaged (<first problem>)." and one notice with the data-model text; call it once after the open status line (mainwindow.cpp:199)

## Phase 4: User Story 2 (P2)

- [X] T013 [US2] Add `static Result<DocumentBridge> attachNewestIntact(WorkspaceService&, std::string branch, std::string* shownRevision)` to include/midigenesis/workspace/document_bridge.h and src/workspace/document_bridge.cpp: refuses a writable service ("ws.bridge.read_only_only"); tries the head; on ws.blob.* / ws.envelope.* errors walks `history(branch, 1000)` newest first and attaches the first `snapshotAt` that reads
- [X] T014 [US2] In attachImpl, only when `damage_` has problems, replace the bridge attach by `attachNewestIntact` (one line) and set `damagedNewest` / `shownRevision`

## Phase 5: User Story 3 (P1)

- [X] T015 [US3] Set `checkedOffWindowThread` from the worker (thread id differs from the window's); an intact song takes the unchanged writable path

## Phase 6: Polish

- [X] T016 Planted fault: `checkSongFile` returns an empty SongDamage at once; ac01 must fail (the edit is stored, the bytes change); restore
- [X] T017 Build mg_studio_tests (when the lead assigns the build) and run `^backlog\.mg4049\.`, test_fault_corruption, the workspace open tests (`^test_(workspace|document|recovery|open_progress)`), and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 → T002..T007 (tests first) → T008 → T009 → T010 → T011 → T012 → T013 → T014 → T015 → T016 → T017.
US2 depends on US1's damaged path; US3 needs only T009/T010.

## Implementation strategy

MVP is US1 plus US3 (no write into a damaged file; intact songs unchanged). US2 follows on the same branch.

## Phase 7: Convergence

- [X] T018 While the check runs, the window keeps answering input and, after 500 ms, the open's progress dialog shows "Checking the song file" with Cancel; the check's phase is still reported once (a wait callback that the window sets, not the open observer); a Cancel during the check ends the open after the check, before anything is stored (src/gui/document.cpp/.h, src/gui/mainwindow.cpp) per FR-007, Clarification 1 (partial)
- [X] T019 Studio test on the person's way (tests/gui/test_mg4049_damaged_song_guard.cpp, slot `checkShowsProgress`, backlog.mg4049.ac08_check_shows_progress): a check held open by a test seam; the dialog shows "Checking the song file", a second open meanwhile is refused (doc.open.busy: input is answered), Cancel ends the open as cancelled with the song bytes unchanged and no safety copy per FR-008, SC-003 (partial)

## Phase 8: Convergence

- [X] T020 While the song file is checked, handle the person's input only while the progress dialog is shown (otherwise only paint events), and refuse a second open in the document's open itself (doc.open.busy), so the New Song ways (quick start, AI new song window) cannot attach a song while one opens (src/gui/mainwindow.cpp songCheckWait, src/gui/document.cpp attachWorkspace) per FR-007, amendment 001 (partial)
- [X] T021 Once the song file has been upgraded in this open, honour no Cancel in the later phases and show none in the progress dialog, so the open never ends as "cancelled; nothing was changed" after the file was written (src/gui/document.cpp attachImpl, src/gui/mainwindow.cpp openSongWorkspace) per amendment 001 (contradicts)
- [X] T022 Studio tests on the person's way (tests/gui/test_mg4049_damaged_song_guard.cpp): a New Song attach while an open's check is held is refused doc.open.busy and creates nothing; an older song held in its check after the upgrade shows no Cancel, Escape and closing the dialog do not end it, and the open ends upgraded and writable, never "cancelled" per FR-007, amendment 001 (missing)
- [X] T023 Amendment 001: the old damaged song is refused, not shown read-only, as a change of FR-002; Cancel ends only before the upgrade; the busy refusal covers every way to open. Contract: the version shown is named in the notice (not the status bar); rows for an older song (upgraded), an empty file, an old damaged song (refused), a cancelled open and a second open (busy) (specs/4049-*/amendments/001.md, contracts/damaged-song-open.md) per FR-002, FR-007 (contradicts)
- [ ] T024 Build, run `^backlog\.mg4049\.`, test_open_progress, the workspace, document and recovery tests and test_fault_corruption with full logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/; a planted fault for T020-T021 (the busy guard and the Cancel after an upgrade) turns the new tests red; revert per FR-008 (partial)
