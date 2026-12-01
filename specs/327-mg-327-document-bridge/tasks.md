# Tasks: MG-327 Document bridge

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/document-bridge.md, quickstart.md
**Tests**: required (constitution V test-first; spec SC-001..SC-005)

## Phase 1: Setup

- [X] T001 Create the research note docs/round3/research/mg-327-document-bridge.md and register sources S520, S521, S523 in docs/research/sources.json and docs/research/source-register.md (run `python -I scripts/research_check.py`)

## Phase 2: Foundational (blocking)

- [X] T002 Declare the Qt-free `DocumentBridge` API exactly as in contracts/document-bridge.md in include/midigenesis/workspace/document_bridge.h ("undo/redo bounded to 200"; label <= 2000 bytes)
- [X] T003 Write the core check tests/core_standalone/workspace_document_bridge_check.cpp and register `core.workspace_document_bridge_standalone` in tests/CMakeLists.txt (all presets); build it against the header only and save the red log to .autonomy/evidence/MG-327/red.log

## Phase 3: User Story 1 - Every edit is a saved version (P1)

**Independent test**: edits commit one version each; reattach shows the same score (FR-001, FR-002, FR-003, SC-003, SC-005)

- [X] T004 [US1] Implement `attach`, `head`, `score`, `token`, `edit` (manual_edit; attached plan becomes detached with reason "manual edit: <label>"; noop refused `ws.bridge.noop`) in src/workspace/document_bridge.cpp
- [X] T005 [US1] Core check cases: three edits = three new versions, reattach reproduces byte-identical canonical score for N = 1, 10, 50; failed edit leaves head unchanged (tests/core_standalone/workspace_document_bridge_check.cpp)

## Phase 4: User Story 2 - Shared base revision checks (P1)

**Independent test**: stale approval and stale manual edit both refused with `ws.service.stale`, head unchanged (FR-005, FR-007, SC-001)

- [X] T006 [US2] Implement `approve` (base token parsed with `RevisionToken::parse`, malformed refused `ws.bridge.token`, never substituted), `commitEnvelope` and `refresh` in src/workspace/document_bridge.cpp
- [X] T007 [US2] Core check: table of {manual edit, approval} x {current, stale} using a second bridge as the other writer; refresh after another writer (tests/core_standalone/workspace_document_bridge_check.cpp)

## Phase 5: User Story 3 - Shared lock checks (P1)

**Independent test**: manual edit and approval touching the same locked note both refused `ws.service.locked` (FR-004, SC-002)

- [X] T008 [US3] Kind selection lock_change iff lock summary differs, in src/workspace/document_bridge.cpp
- [X] T009 [US3] Core check: lock a track by a lock_change edit; manual edit and approval of a note on it refused with the same code; unlock then edit succeeds (tests/core_standalone/workspace_document_bridge_check.cpp)

## Phase 6: User Story 4 - Undo and redo as versions (P2)

- [X] T010 [US4] Implement `undo`/`redo`/`canUndo`/`canRedo` over service `restore` (kinds undo/redo; redo cleared by edit/approve/commitEnvelope; empty list -> `ws.bridge.empty`) in src/workspace/document_bridge.cpp
- [X] T011 [US4] Core check: edit, edit, undo, redo contents and history length; read-only store refuses edit/undo with `ws.service.read_only` and keeps head (tests/core_standalone/workspace_document_bridge_check.cpp)

## Phase 7: User Story 5 - Studio integration and legacy mode (P2)

**Independent test**: attached StudioDocument on SQLite; composer approval after a manual edit refused; legacy tests unchanged (FR-009, FR-010, FR-012, FR-013, SC-004)

- [X] T012 [US5] Write tests/gui/test_document_workspace.cpp (QtTest): attach to a temporary workspace, apply/setComposition/undo/redo through StudioDocument, reopen in a second document and compare scores, approve with stale token refused, legacy token approve semantics, save exports head .mgproj; second attach while locked opens read-only
- [X] T013 [US5] Add attached mode, `approve`, `revisionToken`, `lastErrorCode`, `attachWorkspace` to src/gui/document.h and src/gui/document.cpp; link mg_workspace_qt in src/gui/CMakeLists.txt
- [X] T014 [US5] Record the document token at session start and approve through `StudioDocument::approve` in src/gui/composer_session.h and src/gui/composer_session.cpp
- [X] T015 [US5] Add `workspaceDir` option and attach block in src/gui/mainwindow.h/.cpp (separate block) and `--workspace <dir>` in src/gui/main.cpp

## Phase 8: Polish

- [X] T016 Run `python -I scripts/workspace_access_check.py`, Release build, targeted ctest and the core-only build/test; save logs under .autonomy/evidence/MG-327/
- [X] T017 Update docs/round3/adr/0001-workspace.md ownership table row for StudioDocument with "MG-327: attached mode implemented behind --workspace"

## Dependencies

T001 independent; T002 -> T003 -> T004 -> (T006, T008, T010) -> T012..T015 -> T016 -> T017. Optional real validation
(owner walkthrough of `--workspace` in the studio) is separate and not claimed.

## Parallel opportunities

T001 with T002..T003; T014 and T015 after T013.

## MVP

User Story 1 + 2 (bridge with shared stale check).

## Phase 9: Convergence

- [X] T018 Clear the undo and redo lists in `DocumentBridge::refresh()` when the observed head changed (another writer committed) in src/workspace/document_bridge.cpp per FR-006/FR-008 (partial)
- [X] T019 Replace the trailing comment in checkUndoRedo with assertions (first undo after a lock change reverts the lock; lists empty after another writer's commit and refresh) in tests/core_standalone/workspace_document_bridge_check.cpp per Edge Cases (partial)
- [X] T020 Document in specs/327-mg-327-document-bridge/contracts/document-bridge.md that undo/redo of the person's own lock change is allowed (restore kinds) and that a refresh to another writer's head clears undo/redo per US4 (partial)
