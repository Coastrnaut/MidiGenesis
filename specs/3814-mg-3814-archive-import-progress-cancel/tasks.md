# Tasks: Archive import shows progress and can be cancelled (MG-3814)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/import-progress.md, quickstart.md

## Phase 1: Setup

- [x] T001 Register `backlog.cap_0614.ac03_show_archive_import_progress_cancel` for tests/gui/test_archive_import_progress.cpp in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 2: Foundational (progress in the core)

- [x] T002 Add include/midigenesis/workspace/import_progress.h and src/workspace/import_progress.cpp: steps "check, unpack, verify, read_versions, create, finish, done", `importStepText` (texts of contracts/import-progress.md), `importFraction` ("never decreases; done = 1"), `ImportObserver`
- [x] T003 Let `extractContainerEntry` report each written block and stop on a "no" in include/midigenesis/workspace/archive_container.h and src/workspace/archive_container.cpp; the unfinished file is removed
- [x] T004 Let `inspectArchive` (include/midigenesis/workspace/archive.h, src/workspace/archive.cpp) and `verifyBackupForRestore` / `restoreBackupAsNewWorkspace` (include/midigenesis/workspace/restore.h, src/workspace/restore.cpp) take an optional observer: unpack by bytes, verify, read_versions by version, create
- [x] T005 Report check and finish in `importArchiveAsNewWorkspace` (include/midigenesis/workspace/archive_import.h, src/workspace/archive_import.cpp) and return `ws.import.cancelled` after a stop; clean-up as for a failure

## Phase 3: User Story 1 - See how far the import is (P1)

**Goal**: FR-001..FR-003, FR-008. **Independent test**: `backlog.cap_0614.ac03_show_archive_import_progress_cancel`, first part.

- [x] T006 [US1] Add src/gui/archive_import_progress.h and src/gui/archive_import_progress.cpp: worker thread, window-modal progress window `archiveImportProgress` with accessible name, step text and percentage, updates only when the step or percent changes
- [x] T007 [US1] Call the helper from `MainWindow::importArchive` in src/gui/mainwindow.cpp
- [x] T008 [P] [US1] Write tests/gui/test_archive_import_progress.cpp, first part: a song of many versions exported and imported through the window; six steps in order, percent never decreases, 100% at the end, same versions as the source

## Phase 4: User Story 2 - Cancel without leftovers (P1)

**Goal**: FR-004..FR-006. **Independent test**: same test, second part.

- [x] T009 [US2] Cancel (button, Escape, close button) sets the stop answer and shows "Cancelling..." in src/gui/archive_import_progress.cpp; the message for `ws.import.cancelled` per the contract
- [x] T010 [US2] Extend tests/gui/test_archive_import_progress.cpp: cancel in each of the six steps leaves only the archive in the folder and the archive's bytes unchanged, says cancelled; a second import to the same name works; Escape cancels; a damaged archive keeps its message

## Phase 5: Polish

- [X] T011 Build and run the quickstart regex; run test_studio_backup and the archive and restore core tests (FR-007)
- [X] T012 Fail check: with the stop answer ignored in src/workspace/archive_import.cpp the test fails; record it in specs/3814-mg-3814-archive-import-progress-cancel/quickstart.md
- [X] T013 Run `^governance\.(interface_index|r6_test_honesty)$` and the ux checks of `mg_repo_check`; regenerate tests/resources/generated files they name (2026-12-21: interface_index 0 defects, inventory, catalogue and panel checks pass; r6_test_honesty and ux.capability_map fail only for names already on main: backlog.cap_0039.ac03/ac04 and studioBatchSend/studioBatchCollect)

## Dependencies

T002 -> T003 -> T004 -> T005 -> T006 -> T007; T001 and T008 with T006; T009 -> T010 -> T011 -> T012 -> T013.

## Parallel example

T008 (test file) can be written while T006 (window) is written.

## Implementation strategy

MVP is US1 on top of the core observer; US2 uses the same observer's answer.
