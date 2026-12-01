# Implementation Plan: MG-377 Revision graph

**Branch**: `worktree-agent-a2bcd5c1937cd151c` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free, read-only revision graph model to the core workspace module
(`include/midigenesis/workspace/revision_graph.h`, `src/workspace/revision_graph.cpp`): `RevisionGraph` holds the
immutable revision records and branch heads of one store snapshot (loaded by walking parent links from every head),
answers parents/children/ancestor/nearest-common-ancestor queries, and `checkGraph` reports structural findings
(missing heads/parents, forward parents, cycles, sequence gaps/duplicates, roots, branch chains and fork points). The
service gains `graph()` and `verifyGraph(content)`; content verification re-decodes every envelope through the
verified blob store and compares the recomputed component hashes with the record. History rewriting is refused by the
storage layer itself: both stores' `setBranchHead` accept only a descendant of the current head
(`ws.store.constraint`). No migration: the MG-319 `revisions`, `revision_parents` and `branches` tables already hold
the graph.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace (MG-319 schema, MG-320 envelope, MG-321 blob store, MG-322 service);
mg_workspace_qt (MG-323 SQLite store) for the storage guard only
**Storage**: existing tables; no migration, no schema version change
**Testing**: `core.workspace_revision_graph_standalone` (all presets incl. core-only; MemoryWorkspaceStore and
hand-built record sets); Qt test `test_workspace_versions` (SQLite store on a temporary directory: head guard,
duplicate refusal, failed commit rollback, graph check after reopen)
**Target Platform**: Windows x64
**Performance Goals**: graph load reads each reachable revision once (O(V+E)); check is O(V+E); content verification
reads each version's blobs once
**Constraints**: mg_core no Qt/network; ADR 0008 (only service/store implementations write); read paths use one
consistent `StoreReader` snapshot
**Scale/Scope**: workspaces of thousands of versions; no paging needed at this size

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets, no new dependency |
| II Local-first, deterministic core | Pass: Qt-free/network-free model in mg_core; deterministic ordering by sequence |
| III Modular | Pass: additive read API; storage guard is defense in depth behind the service |
| V Test-first | Pass: red-phase build log recorded before implementation |
| VI Honest | Pass: automated tests only; power-loss durability not claimed (SQLite assumptions, S651) |
| VII Privacy | Pass: findings carry ids and codes only, no score text, paths or credentials |
| Studio 2.0 | Pass: append-only history, single writer authority, no history rewriting |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/377-mg-377-revision-graph/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/revision-graph.md
└── checklists/requirements.md, checklists/graph-quality.md
docs/round3/research/mg-377-revision-graph.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/revision_graph.h   (new, Qt-free)
src/workspace/revision_graph.cpp                 (new)
include/midigenesis/workspace/service.h          (graph(), verifyGraph())
src/workspace/service.cpp
src/workspace/store.cpp                          (memory store head-advance guard)
src/workspace_qt/sqlite_store.cpp                (SQLite head-advance guard)
(mg_core globs src/workspace/*.cpp; no CMake change)
tests/core_standalone/workspace_revision_graph_check.cpp
tests/workspace_versions.cmake                   (new, included from tests/CMakeLists.txt)
tests/workspace_qt/test_workspace_versions.cpp   (new Qt test, SQLite)
```

**Structure Decision**: one new core header/source pair next to the service; the store guard lives in the two store
implementations (the only files allowed to write version records, ADR 0008).

## Thread and transaction boundaries

- `graph()`/`verifyGraph()` open one read snapshot (`store.read()`), so a concurrent commit is either fully visible or
  not at all. They run on any thread that may read the store (SQLite: thread-owned connection per MG-323).
- The head guard runs inside the existing commit write transaction; a refusal propagates and the transaction is rolled
  back (nothing visible). Atomicity of revision + parents + head + event is the existing single transaction.

## Fixture and oracle

- Fixture A (service-built): main with 3 edits, undo, redo, restore; draft "alt" forked at version 2 with 2 commits;
  merge of alt into main. Oracle: hand-listed node count, edge count (sum of parents), nearest common ancestor of the
  heads = the alt head after the merge (merge parent) and the fork version before it.
- Damaged record sets (pure): one per finding code, built by copying fixture records and breaking one invariant.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Guard in both stores | "No destructive rewrite" must hold for any writer path | Service-only check (a future path could bypass it) |
| Walk from heads | No listing query in the port; avoids a port change | New `allRevisions()` port method (conflicts with concurrent port work) |
