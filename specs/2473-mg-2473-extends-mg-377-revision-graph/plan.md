# Implementation Plan: MG-2473 Revision graph residuals

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three Qt-free proofs in one new test program, no product change expected:

1. **ac01** merge-base rivals: a criss-cross history built with `RevisionGraph::fromRecords` (revision_graph.h:33,
   pure). Root r1; branches give r2 and r3; two merges m4 = (r2, r3) and m5 = (r3, r2); heads h6 on m4 and h7 on m5.
   h6 descends from m4 only and h7 from m5 only, so the common ancestors are r1, r2 and r3, and the nearest ones (the
   rivals) are r2 and r3: both common, neither an ancestor of the other. The test computes the
   rival set itself (common ancestors with no common-ancestor descendant) and expects
   `nearestCommonAncestor(h6, h7) == nearestCommonAncestor(h7, h6) == r3` (higher sequence). Control: the existing
   one-answer fork (r2 for two children of r2). Planted `planted-earlier-rival`: a test-side rule returning the
   lowest-sequence rival is compared with the product and must differ.
2. **ac02** auditioned comp: an in-memory song (3 versions on main) and a `TakeComp` (take_comp.h) whose audition runs
   through a Qt-free `transport::TransportState` as tests/core_standalone/take_comp_check.cpp does; accept refused
   before the audition (`ws.comp.not_auditioned`), allowed after. Then `WorkspaceService::graph()` has 4 nodes, the new
   node's `parents[0]` is the start head, the 3 earlier `RevisionRecord`s are field-equal to a copy taken before, and
   `verifyGraph(true)` is ok with `contentChecked`. Planted `planted-changed-content`: `corruptBlobForTest` (store.h:616)
   on an earlier version's score blob; `verifyGraph(true)` must report `ws.graph.content` naming that revision.
3. **ac03** session restart: `orch::SessionService` (session_service.h:80) creates a session on main (tasks' base
   revision = the head); two tasks are moved to running, `markDispatchIntent` on one; a second `SessionService` on the
   same store runs `recoverAfterRestart`; expect uncertain + interrupted, graph records equal before and after, every
   task's `baseRevision` a node of the graph, and a counting provider at 0 calls (none is reachable: the service holds
   no provider). Planted `planted-missing-base`: a hand-made `TaskRecord` copy with a base id not in the graph must be
   flagged by the same membership check.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (workspace, orchestration, core transport) ·
**Storage**: `MemoryWorkspaceStore` · **Testing**: `tests/core_standalone/revision_graph_residuals_check.cpp` on
mg_core_tests, modes ac01/ac02/ac03 · **Constraints**: Qt-free, offline, deterministic · **Scale/Scope**: about 2.5 h

## Constitution Check

Qt-free core; single durable workspace service; no provider; stored projects untouched (in-memory only). PASS.
Post-design: PASS.

## Project Structure

```text
tests/core_standalone/revision_graph_residuals_check.cpp   # new, modes ac01 ac02 ac03
tests/workspace_versions.cmake                             # registers backlog.mg2473.ac01..ac03
```

## Test plan

- Feature regex: `^backlog\.mg2473\.ac0[1-3]$`
- Regression: `^core\.workspace_revision_graph_standalone$|^backlog\.cap_0223\.ac04_comp_takes_then_accept$|^core\.orchestration_tasks$`
- Planted: `planted-earlier-rival`, `planted-changed-content`, `planted-missing-base`.

## Splits

Under 3 h, none needed. If it runs over: part 1 = ac01 (pure graph), part 2 = ac02 + ac03.

## Complexity Tracking

None.
