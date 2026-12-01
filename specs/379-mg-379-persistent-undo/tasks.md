# Tasks: MG-379 Persistent undo

**Input**: specs/379-mg-379-persistent-undo/ (spec.md, plan.md, research.md, data-model.md, contracts/persistent-undo.md)
**Tests**: required (constitution V). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register `core.workspace_persistent_undo_standalone` (workspace_persistent_undo_core_check, mg_core only, PASS "workspace_persistent_undo_check: OK") in tests/workspace_versions.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/workspace_persistent_undo_check.cpp: independent reference stack simulation (oracle), scripted sequence (edits, lock change, attached plan, undo, undo, redo, new edit, undo, another writer, merge), restart by destroying service and bridge, refusals
- [X] T003 Build the target; record the red log in .autonomy/evidence/MG-379/red.log

## Phase 3: User Story 1 - undo after reopen (P1)

- [X] T004 [US1] Declare UndoState and WorkspaceService::undoState in include/midigenesis/workspace/service.h
- [X] T005 [US1] Compute the history object in prepare (push/undo/redo per data-model.md transitions) and record it in the revision.committed payload in src/workspace/service.cpp
- [X] T006 [US1] Implement undoState(branch) (head history + top nodes; at most three lookups) in src/workspace/service.cpp
- [X] T007 [US1] DocumentBridge reads the durable state (attach, after every commit, refresh); remove in-memory lists and kMaxBridgeUndo in include/midigenesis/workspace/document_bridge.h and src/workspace/document_bridge.cpp
- [X] T008 [US1] Tests: oracle equality after every step, before and after restart; content hashes of undo/redo results equal the oracle (tests/core_standalone/workspace_persistent_undo_check.cpp)

## Phase 4: User Story 2 - explicit semantics (P1)

- [X] T009 [US2] Undo/redo require restoreTarget equal to the current top (ws.service.undo), checked in prepare so stage agrees, in src/workspace/service.cpp
- [X] T010 [US2] Update tests/core_standalone/workspace_document_bridge_check.cpp: refresh after another writer offers undo of that change (no clearing); history only grows
- [X] T011 [US2] Update tests/gui/test_document_workspace.cpp: a reopened document can undo the last edit

## Phase 5: User Story 3 - refusals (P2)

- [X] T012 [US3] Tests: stale base, read-only store, mismatching target via restore and via the shared revision.restore command, nothing to undo/redo; head unchanged each time

## Phase 6: Polish

- [X] T013 [P] Qt slot undoAfterReopen in tests/workspace_qt/test_workspace_versions.cpp (SQLite file closed and reopened between undo/redo steps)
- [X] T014 [P] Research note docs/round3/research/mg-379-persistent-undo.md; source S654 in sources.json, source-register.md, research-review.md
- [X] T015 Release build, targeted ctest (persistent_undo, document_bridge, read_model, writer, service, test_workspace_versions, test_document_workspace, ws_cli, governance.architecture/edit_paths), core build and ctest; logs in .autonomy/evidence/MG-379/

## Dependencies

T001-T003 -> US1 -> US2 -> US3 -> Polish. T013/T014 independent.

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001, NFR-002 | T005, T006 |
| FR-002, FR-003 | T005, T008, T009 |
| FR-004 | T008, T013 |
| FR-005 | T009, T012 |
| FR-006 | T007, T010, T011 |
| FR-007 | T008 (restore pushes) |
| NFR-001 | T015 core build |

## Implementation strategy

MVP = US1 + US2 together (the semantics and the durability are one mechanism).

## Phase 7: Convergence

- [X] T016 Add a check that the person can undo an agent proposal on a draft branch (and the agent cannot) in tests/core_standalone/workspace_persistent_undo_check.cpp per Spec Edge Cases (partial)
