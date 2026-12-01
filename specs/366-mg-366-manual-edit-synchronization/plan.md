# Implementation Plan: MG-366 Manual edit synchronization

**Branch**: worktree branch (spec dir `366-mg-366-manual-edit-synchronization`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core module `include/midigenesis/orchestration/edit_sync.h` + `src/orchestration/edit_sync.cpp` (mg_core):

- `SyncTask{task, reads, scope, final}`: what the caller (session) knows about each task.
- `synchronize(service, ids, tasks, head, at)`: one pass against `head`: MG-364 `evaluateInvalidation` for tasks (base = each task's latest known version is not tracked here; the pass compares the previous head given by the caller) and, for each pending candidate (MG-363 list minus stale-labelled, minus candidates whose base is `head`), MG-365 `rebaseCandidate`. Returns `SyncReport{headToken, staleTasks, rebased, conflicts, unchanged}`. Read-only: computed, nothing stored.
- `SyncedDocument`: wraps a `ws::DocumentBridge` and a task list; `edit`, `undo`, `redo` and `switchBranch(name)` run the gesture through the bridge (unchanged compare-and-commit) and, when a new version results, call `synchronize` with the previous and new heads; `lastReport()`.
- Task staleness per pass: `upstreamChange(previousHead, newHead)` against each non-final task's reads; labels via `recordStaleLabels` (causing revision = new head).

## Technical Context

C++20 MSVC /W4 /WX; dependencies MG-327 bridge, MG-363/364/365; storage: events only; tests `tests/unit/test_edit_sync.cpp`: stale approval and stale agent commit refused after a manual edit (accepted version unchanged); disjoint edit -> bass candidate rebased and approvable keeping the edit; conflicting edit -> drum candidate staged; undo pass; branch switch pass; repeated pass idempotent; read-only. Qt-free `core.edit_sync`.

## Constitution Check

II pass; V test-first; Studio 2.0: every gesture is the person's compare-and-commit, passes never approve or dispatch. Post-design pass.

## Project Structure

```text
include/midigenesis/orchestration/edit_sync.h, src/orchestration/edit_sync.cpp
tests/unit/test_edit_sync.cpp, tests/core_standalone/edit_sync_check.cpp
docs/round3/research/mg-366-manual-edit-synchronization.md; source S634
```
