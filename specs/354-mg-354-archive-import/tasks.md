# Tasks: MG-354 Archive import

**Input**: `specs/354-mg-354-archive-import/` (spec, plan, research, data-model, contracts).
**Tests**: test-first: red-phase log under `.autonomy/evidence/MG-354/` before implementation.

## Phase 1: Setup

- [X] T001 Record the base commit in `.autonomy/evidence/MG-354/source-revision.txt`

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/core_standalone/workspace_archive_import_check.cpp`: a test-only raw writer (explicit names, data, method, flags, made-by, external attributes, declared sizes); the name-rule table; at least 20 hostile archives each refused with its code (plan Testing list) and, after each, no target, no `.importing-*` folder and no `evil`/`x` file in the test root or its parent; tight limits (`maxAssetBytes`, `maxEntries`) refused with `ws.archive.limit`
- [X] T003 [P] Write `tests/workspace_qt/test_workspace_archive_import.cpp` (export, import, compare; sources unchanged; existing target; newer schema; tampered hash) and extend `tests/gui/test_studio_backup.cpp` with `actionImportArchive` and `MainWindow::importArchive`
- [X] T004 Declare `include/midigenesis/workspace/archive_import.h` with stub source; register `workspace_archive_import_core_check` and `test_workspace_archive_import` (RUN_SERIAL) in `tests/workspace_saving.cmake`; build; save the failing run as `.autonomy/evidence/MG-354/red-phase.log`

## Phase 3: User Story 2 - hostile archives refused (P1)

- [X] T005 [US2] Implement `validateArchiveEntryName` and `validateArchiveEntries` in `src/workspace/archive_import.cpp` (rule order per plan; limits per data-model "declared ratio 100 (stored entries: exactly 1)")
- [X] T006 [US2] Implement `readArchiveManifest` (gate 2: 1 MiB, `mg.archive/1`, exact entry set, manifest first)

## Phase 4: User Story 1 - import as new workspace (P1)

- [X] T007 [US1] Implement `importArchiveAsNewWorkspace` (target checks, gates 1-2, staging `inspectArchive`, MG-349 restore, `archive.imported` event, assets and `LICENCES.json`, cleanup and target removal on late failure)

## Phase 5: User Story 3 - studio (P2)

- [X] T008 [US3] File > Import Portable Archive as New Workspace... and `MainWindow::importArchive` in `src/gui/mainwindow.{h,cpp}`
- [X] T009 [US3] Keyboard, capability and UX inventory rows; regenerate the inventory

## Phase 6: Polish

- [X] T010 [P] Research note `docs/round3/research/mg-354-archive-import.md`; sources S772, S773 (reused S771); `python -I scripts/research_check.py`
- [X] T011 Release build, targeted and regression ctest, Qt-free core build and core ctest (-j 16); evidence README
- [X] T012 Commit the feature

## Dependencies

T001 → T002/T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010/T011 → T012.

## Requirement mapping

| Requirement | Tests |
|---|---|
| FR-001, FR-002, FR-006 | core hostile matrix and name table |
| FR-003, FR-004 | test_workspace_archive_import (round trip, tampered hash) |
| FR-005 | sources unchanged; existing target |
| FR-007 | test_studio_backup |

## Optional real validation (separate, not claimed)

- Archives produced by other tools or received from other machines.

## Phase 7: Convergence

- [X] T013 Refuse an archive whose manifest schema version is outside 1..kSchemaVersion with `ws.restore.schema` before extraction in `src/workspace/archive_import.cpp` (gate 2) and assert the code in `tests/workspace_qt/test_workspace_archive_import.cpp` per Spec Edge Cases (partial)
