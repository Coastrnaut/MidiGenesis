# Tasks: MG-386 Revision restore

**Input**: specs/386-mg-386-revision-restore/ (plan.md, spec.md, data-model.md, contracts/revision-restore.md, research.md)
**Tests**: required (test-first; red phase recorded before implementation).

## Phase 1: Setup

- [X] T001 [P] Register source S734 (git-revert) in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; write docs/round3/research/mg-386-revision-restore.md

## Phase 2: Foundational

- [X] T002 Declare include/midigenesis/workspace/revision_restore.h (RestorePreview, previewRestore, restoreVersion) with stub definitions in src/workspace/revision_restore.cpp
- [X] T003 Write tests/core_standalone/workspace_revision_restore_check.cpp and tests/gui/test_studio_restore.cpp; register `core.workspace_revision_restore_standalone` in tests/workspace_alternatives.cmake; record red phase in .autonomy/evidence/MG-386/

## Phase 3: User Story 1 - restore without losing anything (P1)

- [X] T004 [US1] Implement DocumentBridge::restoreTo (kind restore, restoreTarget, restore decision) in src/workspace/document_bridge.cpp
- [X] T005 [US1] Implement restoreVersion (resolution, ws.restore.unknown, ws.restore.nothing) in src/workspace/revision_restore.cpp
- [X] T006 [US1] Tests: hash equality, one version and one decision more, metadata target, all versions loadable, graph check with content, undo/redo, refusals write nothing

## Phase 4: User Story 2 - named version and other branch (P2)

- [X] T007 [US2] Tests: restore by named version and from another branch (source branch head unchanged)

## Phase 5: User Story 3 - preview (P2)

- [X] T008 [US3] Implement previewRestore (MG-383 diff and summary; nothingToRestore) and tests that it equals the diff and writes nothing

## Phase 6: Studio

- [X] T009 StudioDocument::previewRestore / restoreVersion / historyEntries in src/gui/document.{h,cpp}; MainWindow "Res&tore version..." (list -> confirm with summary -> restore) in src/gui/mainwindow.{h,cpp}
- [X] T010 tests/gui/test_studio_restore.cpp passes (real files, reopen, window command)

## Phase 7: Polish

- [X] T011 Regenerate docs/round3/ux/inventory.*, capability-map rows, docs/round3/architecture/edit-paths.md (studio restore row)
- [X] T012 Release build, targeted Release ctest, Qt-free core build and core ctest (-j 16); evidence README in .autonomy/evidence/MG-386/

## Dependencies

T002-T003 first; US1 before US2/US3; studio after US1. T001 parallel. Depends on MG-383 (`resolveVersionRef`, diff).
