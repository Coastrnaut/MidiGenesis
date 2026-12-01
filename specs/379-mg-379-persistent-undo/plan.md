# Implementation Plan: MG-379 Persistent undo

**Branch**: `worktree-agent-a2bcd5c1937cd151c` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Undo and redo keep their MG-327 meaning (append a version equal to the target, never move a head back) but their
stacks become durable. Each commit records, in its `revision.committed` payload (MG-378), a `history` object: the undo
and redo stack tops after this version (node references) and the node this version pushed (`value`, `next`, `depth`).
A stack node is identified by the revision that pushed it, so stacks are persistent linked lists shared by all
versions, and the state of any head is read with at most three record lookups. The service computes the history inside
`prepare` (so `stage` and `commit` agree), enforces that undo/redo name the current top (`ws.service.undo`), and
exposes `undoState(branch)`. `DocumentBridge` drops its in-memory lists and reads the durable state after attach,
every commit and refresh. No migration.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace (MG-322 service, MG-327 bridge, MG-377 graph, MG-378 metadata payload,
`eventsFor`)
**Storage**: existing `events` payload; no migration
**Testing**: `core.workspace_persistent_undo_standalone` (MemoryWorkspaceStore: oracle sequences, restart by dropping
service and bridge, refusals); updated `core.workspace_document_bridge_standalone`; Qt `test_workspace_versions`
slot `undoAfterReopen` (SQLite file closed and reopened); updated `test_document_workspace` (studio document reopened
can undo)
**Constraints**: Qt/network-free core; ADR 0008; edit-path inventory unchanged (undo/redo still end in `restore`)
**Scale/Scope**: unbounded depth; O(1) lookups per undo/redo/state read

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass |
| V Test-first | Pass: red build recorded |
| VI Honest | Pass: automated restart simulation and real SQLite reopen; no human claims |
| VII Privacy | Pass: stack data is revision ids and counts only |
| Studio 2.0 | Pass: undo appends through the same compare-and-commit path; no history rewriting |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/service.h          (UndoState, undoState())
src/workspace/service.cpp                        (history computation in prepare, payload, undo validation, undoState)
include/midigenesis/workspace/document_bridge.h  (durable state instead of lists; kMaxBridgeUndo removed)
src/workspace/document_bridge.cpp
tests/core_standalone/workspace_persistent_undo_check.cpp (new)
tests/core_standalone/workspace_document_bridge_check.cpp (refresh semantics updated)
tests/gui/test_document_workspace.cpp            (reopened document can undo)
tests/workspace_qt/test_workspace_versions.cpp   (undoAfterReopen)
tests/workspace_versions.cmake
docs/round3/research/mg-379-persistent-undo.md
```

## Thread and transaction boundaries

The history of the new version is computed from the head re-read inside the write transaction (compare-and-commit),
so two writers cannot both pop the same node: the second is refused as stale. `undoState` reads one snapshot.

## Fixture and oracle

Scripted sequence on main: E1, E2 (lock change), E3 (attached plan via a compile-shaped commit), U, U, R, E4, U, plus
another writer's commit and a merge. Oracle: a reference simulation of the two stacks in the test (plain vectors,
written independently of the service) giving, after every step, the expected undo/redo targets and depths and the
expected content hash. Restart: destroy service and bridge, reopen on the same store, compare state and continue.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Persistent linked stacks keyed by pushing revision | O(1) state reads, exact after restart | Replaying history on attach (O(n), window truncation changes results) |
| Strict target check for undo/redo | Keeps stacks consistent across front ends | Free-form undo kind (stacks could diverge) |
