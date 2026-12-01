# Tasks: MG-349 Restore verification

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/restore.md
**Tests**: required (test-first; red phase in `.autonomy/evidence/MG-349/`)

## Phase 1: Setup

- [X] T001 Register `core.workspace_restore_standalone` (tests/core_standalone/workspace_restore_check.cpp) and `test_workspace_restore` (tests/workspace_qt/test_workspace_restore.cpp, RUN_SERIAL) in tests/workspace_saving.cmake
- [X] T002 Research note docs/round3/research/mg-349-restore-verification.md; sources S704, S705 registered (sources.json, source-register.md, research-review.md)

## Phase 2: Foundational

- [X] T003 Header include/midigenesis/workspace/restore.h per contracts/restore.md with a stub src/workspace/restore.cpp

## Phase 3: User Story 1 - restore as a new workspace (P1)

- [X] T004 [US1] Qt test: back up a real workspace, restore into a new folder; every version id and envelope hash equal, heads equal, `workspace.restored` event with the backup id; original (kept open) file hash after a journal fold, history, heads and event count equal before/after; backup folder file hashes equal, in tests/workspace_qt/test_workspace_restore.cpp
- [X] T005 [US1] Core test: scripted copy store - existing target refused (`ws.restore.exists`), schema "1..kSchemaVersion" (99 → `ws.restore.schema`), no staging folder after failures, in tests/core_standalone/workspace_restore_check.cpp
- [X] T006 [US1] Red phase log .autonomy/evidence/MG-349/red-phase.log
- [X] T007 [US1] Implement verifyBackupForRestore and restoreBackupAsNewWorkspace in src/workspace/restore.cpp

## Phase 4: User Story 2 - damaged backups refused (P1)

- [X] T008 [US2] Qt test cases: flipped bytes (`ws.backup.hash`), truncated copy, manifest altered (`ws.backup.mismatch`), a score blob removed on a raw connection with a rewritten matching manifest (refused by integrity or `ws.restore.content`), newer schema; no target/staging left; original unchanged, in tests/workspace_qt/test_workspace_restore.cpp

## Phase 5: User Story 3 - verify only (P2)

- [X] T009 [US3] Test verifyBackupForRestore reports versionsChecked and leaves the backup files' hashes unchanged, in tests/workspace_qt/test_workspace_restore.cpp
- [X] T010 [US3] Studio: File > Restore Backup as New Workspace... (`actionRestoreBackup`) and `MainWindow::restoreBackup(backupDir, target)` returning the plain result, src/gui/mainwindow.h/.cpp; test in tests/gui/test_studio_backup.cpp

## Phase 6: Polish

- [X] T011 UX inventory regenerated; Release build, targeted ctest, core build/ctest; evidence README in .autonomy/evidence/MG-349/

## Dependencies

Setup → Foundational → US1 → US2 → US3 → Polish.

## Optional real validation (not claimed)

- Restoring from removable media or after a real disk fault.

## Phase 7: Convergence

- [X] T012 Exercise the version-decode refusal: damage a version's envelope while the engine checks pass and a fresh manifest matches; expect ws.restore.content and no target, in tests/core_standalone/workspace_restore_check.cpp per US2/AC2, FR-001 (partial)
