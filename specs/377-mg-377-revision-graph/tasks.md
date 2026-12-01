# Tasks: MG-377 Revision graph

**Input**: specs/377-mg-377-revision-graph/ (spec.md, plan.md, research.md, data-model.md, contracts/revision-graph.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Create tests/workspace_versions.cmake (Qt-free core checks for MG-377..MG-381) and include it from tests/CMakeLists.txt next to workspace_bridges.cmake
- [X] T002 Register core test `core.workspace_revision_graph_standalone` (executable workspace_revision_graph_core_check, links mg_core only, PASS_REGULAR_EXPRESSION "workspace_revision_graph_check: OK") in tests/workspace_versions.cmake
- [X] T003 Register Qt test `test_workspace_versions` (tests/workspace_qt/test_workspace_versions.cpp, links mg_workspace_qt Qt6::Sql) in tests/CMakeLists.txt beside test_workspace_sqlite

## Phase 2: Foundational (tests first)

- [X] T004 Write tests/core_standalone/workspace_revision_graph_check.cpp against contracts/revision-graph.md: fixture A built through WorkspaceService on MemoryWorkspaceStore (3 edits, undo, redo, restore, branch "alt" from version 2 with 2 commits, merge of alt into main)
- [X] T005 Build Release and record the red-phase log (missing header revision_graph.h) in .autonomy/evidence/MG-377/red.log

## Phase 3: User Story 1 - trustworthy record (P1)

**Goal**: graph model and check. **Independent test**: fixture A intact with oracle counts; damaged sets detected.

- [X] T006 [US1] Declare GraphFinding, GraphReport, RevisionGraph, verifyRevisionGraph in include/midigenesis/workspace/revision_graph.h (Qt-free)
- [X] T007 [US1] Implement fromRecords/load (walk parents from every head on one StoreReader), node/children/topologicalOrder in src/workspace/revision_graph.cpp (mg_core globs src/workspace/*.cpp; no CMake edit needed)
- [X] T008 [US1] Implement check(): ws.graph.head_missing, parent_missing, parent_order (parent sequence >= child), parent_duplicate, parents (> 8), cycle (independent DFS), sequence (duplicates, gaps 1..max, reachable count != maxSequence), root (exactly one, sequence 1, on main), branch_missing, orphan, fork in src/workspace/revision_graph.cpp
- [X] T009 [US1] Implement content verification (verified envelope decode, recomputed component hashes vs record, plan state) as ws.graph.content in src/workspace/revision_graph.cpp
- [X] T010 [US1] Add WorkspaceService::graph() and verifyGraph(bool content) (one read snapshot) in include/midigenesis/workspace/service.h and src/workspace/service.cpp
- [X] T011 [US1] Tests: fixture A intact (nodes, edges, branches = oracle); one damaged record set per finding code; corrupted blob -> ws.graph.content naming the revision; read-only store still verifies (tests/core_standalone/workspace_revision_graph_check.cpp)

## Phase 4: User Story 2 - no destructive rewrite (P1)

**Goal**: storage refuses history rewriting. **Independent test**: backwards/sideways head moves refused, head unchanged.

- [X] T012 [US2] MemoryWorkspaceStore setBranchHead: refuse a new head that is not the current head or a descendant (ws.store.constraint) in src/workspace/store.cpp
- [X] T013 [US2] SQLite setBranchHead: same rule (direct-parent fast path, recursive ancestor query fallback) in src/workspace_qt/sqlite_store.cpp
- [X] T014 [US2] Tests: ancestor head, unrelated head, duplicate revision id, non-increasing sequence all refused through a raw StoreTransaction; head and graph unchanged; undo/restore append (core check and test_workspace_versions)

## Phase 5: User Story 3 - atomic saves (P2)

- [X] T015 [US3] Tests: failNextCommitForTest during commit and during restore -> same head token, same maxSequence, graph intact (core check); SQLite: dropped transaction after setBranchHead leaves the head unchanged after reopen (test_workspace_versions)

## Phase 6: User Story 4 - navigation (P3)

- [X] T016 [US4] Implement isAncestor and nearestCommonAncestor (highest-sequence common ancestor) in src/workspace/revision_graph.cpp
- [X] T017 [US4] Tests against the hand-computed oracle of fixture A (fork version before merge; alt head after merge; self; root) in tests/core_standalone/workspace_revision_graph_check.cpp

## Phase 7: Polish

- [X] T018 [P] Research note docs/round3/research/mg-377-revision-graph.md; sources S650-S652 in docs/research/sources.json, docs/research/source-register.md (entries + feature map) and the research-review inventory docs/round3/research/research-review.md
- [X] T019 Run python -I scripts/research_check.py, research_review_check.py, arch_check (governance.architecture), edit_paths_check; save logs in .autonomy/evidence/MG-377/
- [X] T020 Release build + targeted ctest (revision_graph, test_workspace_versions, workspace_service, workspace_document_bridge, workspace_sqlite, governance.architecture); Qt-free core configure/build/test; logs and source-revision.txt in .autonomy/evidence/MG-377/

Optional real validation: none applicable (no UI, no listening, no hardware claim). Power-loss behaviour is not tested
and not claimed.

## Dependencies

Setup -> Foundational (red) -> US1 -> US2 (uses check for "graph unchanged") -> US3 -> US4 -> Polish. T013 and T012
touch different files [parallel-capable]; T018 is independent of code.

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001, FR-006, NFR-002, NFR-003 | T007, T008, T011 |
| FR-002 | T008, T011 |
| FR-003 | T012-T014 |
| FR-004 | T014 |
| FR-005 | T015 |
| FR-007 | T009, T011 |
| FR-008 | T011 (store unchanged after check) |
| FR-009 | T016, T017 |
| FR-010 | T020 (existing service/bridge/sqlite tests) |
| NFR-001 | T020 core-only build |

## Implementation strategy

MVP = US1 + US2 (both P1). US3 and US4 are tests plus small queries on the same module.

## Phase 8: Convergence

- [X] T021 Document RevisionGraph::records() and maxSequence() in specs/377-mg-377-revision-graph/contracts/revision-graph.md per plan: contract (unrequested)
