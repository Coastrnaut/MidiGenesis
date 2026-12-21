# Tasks: Restore the copy made before a file upgrade (MG-1394)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/restore-upgrade-copy.md, quickstart.md

## Phase 1: Setup

- [X] T001 Register the test source tests/gui/test_restore_upgrade_copy.cpp and `backlog.cap_0104.ac01_restore_pre_upgrade_migration_safety` in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 2: Foundational (core, Qt-free)

- [X] T002 Add `MigrationCopyListing` and `listMigrationCopies` ("newest first by date, then name"; staging folders left out; missing folder = empty; wrong parts or size = problem) to include/midigenesis/workspace/migration_safety.h and src/workspace/migration_safety.cpp
- [X] T003 Split src/workspace/restore.cpp into source check and new-folder creation; add `restoreCopyAsNewWorkspace` for `mg.migration-backup/1` (folder check, file version 1..current, integrity, every version decoded, event payload with `fromFileVersion`); refuse a target equal to or inside the source folder with `ws.restore.target` (FR-001..FR-004)

## Phase 3: User Story 1 - Get the song back as it was before the upgrade (P1)

**Goal**: FR-001..FR-005, FR-007, FR-008. **Independent test**: `backlog.cap_0104.ac01_restore_pre_upgrade_migration_safety`.

- [X] T004 [US1] In src/gui/mainwindow.cpp the restore action lists the open song's safety copies first (contract wording; keyboard, accessible name; "A backup folder that I choose" keeps today's way; no list without copies; cancel changes nothing) and restores through `restoreCopyAsNewWorkspace`
- [X] T005 [US1] In src/cli_ws/ws_cli.cpp `restore` calls `restoreCopyAsNewWorkspace` for a folder
- [X] T006 [US1] Write tests/gui/test_restore_upgrade_copy.cpp: the old archive's song unpacked in a temporary folder, opened in the studio (upgrade), edited, copy restored through the action's list; versions and score bytes compared by a separate reader; later edit absent from the restored song and present in the open one; copy checksum unchanged after every attempt; refusals: changed byte, extra file, newer file version, existing target, target inside the copy; nothing left behind; ordinary backup still restores; the command line restores the copy

## Phase 4: User Story 2 - Know that the copy exists (P2)

**Goal**: FR-006. **Independent test**: same test file, status case.

- [X] T007 [US2] Add the safety copy sentence to `backupStatusText` in src/gui/document.cpp (contract wording; nothing when there are none) and cover it in tests/gui/test_restore_upgrade_copy.cpp

## Phase 5: Polish

- [ ] T008 Build `mg_studio_tests`, `mg_core_tests` and `mg_qt_tests` and run the quickstart regex and the command-line restore tests
- [X] T009 Fail check: with the restore step skipped in src/workspace/restore.cpp, and separately with the list skipped in src/gui/mainwindow.cpp, the test fails; record both in specs/1394-mg-1394-mgl-migration-musician-persist/quickstart.md
- [ ] T010 Run `^governance\.(interface_index|r6_test_honesty)$` and the ux checks of `mg_repo_check`; regenerate the tests/resources/generated files they name

## Dependencies

T001 -> T006; T002, T003 -> T004, T005 -> T006; T002 -> T007; all -> T008 -> T009 -> T010.

## Parallel example

T005 (command line) and T007 (status text) touch different files and can be done together after T002 and T003.

## Implementation strategy

MVP is US1. US2 adds one sentence to an existing text.
