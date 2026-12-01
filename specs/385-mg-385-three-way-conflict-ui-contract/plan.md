# Implementation Plan: MG-385 Three-way conflict UI contract

**Branch**: `worktree-agent-aec94cfe4f4226745` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/workspace/merge_conflicts.h` / `src/workspace/merge_conflicts.cpp`: `conflictRows(staged)`
turns every MG-384 conflict into a row (key `<kind>:<identity>`, title, reason code and plain sentence, base / current /
incoming text via `describeMergeValue`, allowed options: keep current always; take incoming, take base and manual except
for plan and lock rows). `resolveConflicts(staged, resolutions)` validates one resolution per row (unknown, duplicate,
missing, disallowed and wrong-kind manual values refused with `ws.merge.resolution`), applies the chosen values with
MG-384's `applyMergeValue`, rebuilds the envelope over the current version (locks recomputed, MG-328 plan rules),
refuses choices that change locked material (`ws.merge.locked`) and returns a conflict-free staged merge (nothing
written). Rows are produced in the staged (deterministic) order. No ancestor -> MG-384 refuses before any rows exist.

Studio: `StudioDocument::stageMerge(source, scope, error)` and `commitMerge(staged, resolutions, label, error)` (stores
the pending edit first; origin guard; the person's merge commit), `versionNames()`; `MergeDialog` (src/gui/merge_dialog.*)
with source, scope (whole song / active track / bar range), Prepare, a six-column table (item, why, base, current,
incoming, choice combo defaulting to keep current) and Merge; MainWindow "Merge from branch..." (Edit menu). UX
inventory regenerated.

## Technical Context

C++20, MSVC /W4 /WX; Qt 6 Widgets for the dialog only | Storage: none new | Testing:
`core.workspace_merge_conflicts_standalone` (rows per kind with the three texts; option sets; determinism over 100
repeats and 200 seeded merges; each choice applied exactly; invalid sets refused with nothing changed; locked choice
refused; keep-current-everywhere equals the staged envelope; no-ancestor refusal for a pure call and for a fabricated
second root in the store) and `test_studio_merge` (dialog prepare writes nothing, rows show the three values, default
keep current, take incoming merges one version with two parents, accessible names, unknown source refused).

## Constitution Check

Pass on all principles; human control (default keep current; the person commits).

## Project Structure

```text
include/midigenesis/workspace/merge_conflicts.h; src/workspace/merge_conflicts.cpp      (new, mg_core)
src/gui/merge_dialog.{h,cpp}; src/gui/document.{h,cpp}; src/gui/mainwindow.{h,cpp}
tests/core_standalone/workspace_merge_conflicts_check.cpp; tests/gui/test_studio_merge.cpp
docs/round3/architecture/edit-paths.md (merge row for the studio); docs/round3/ux/inventory.*; research note
```
