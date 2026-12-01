# Implementation Plan: MG-389 History storage budget

**Branch**: `worktree-agent-aff07b9121ee7c764` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free module `include/midigenesis/workspace/storage_budget.h` / `src/workspace/storage_budget.cpp`:

- `measureStorage(StoreReader&)` -> `StorageReport` from one snapshot: blob totals per kind (MG-321 `BlobKind`), version
  count, referenced bytes (each version's envelope/score/plan/constraints/locks hashes, counted per reference), stored
  bytes of those blobs (each once), shared = referenced - stored, growth per version (bytes of blobs first referenced by
  that version, ascending sequence; sums to the stored version bytes), candidate count and candidate-only bytes,
  checkpoint draft bytes, total stored bytes. Reads only.
- Budget: `StorageBudget{limitBytes, warnPercent}` default 2 GiB / 80; `currentBudget(reader)` folds append-only
  `storage.budget` events (subject = workspace id); `setStorageBudget(service, budget, caller)` appends one (person only,
  limit 1 MiB..1 TiB, percent 1..99); `budgetLevel(report, budget)` -> ok / approaching / over. Never deletes.
- Cleanup: `cleanupCandidates(reader)` lists every assistant candidate (MG-388 definition) with eligibility and reason
  (`base_of_other_work`, `merge_parent`, `branch_head_elsewhere`, `decision`, `task_or_candidate_base`, `checkpoint`,
  `named`, `content_kept_elsewhere`, `not_alone`) and a `rejected` mark (reject decision with base = candidate, or a
  `mode.decision` reject naming an MG-363 record of that candidate). `previewCleanup(reader, revisions)` -> exact plan
  (branches, versions, unique blob hashes and bytes) and a confirmation code (SHA-256 of the canonical plan JSON).
  `WorkspaceService::cleanupCandidates(revisions, confirmation, caller)` recomputes the preview inside the single write
  transaction, refuses if the code differs (`ws.cleanup.changed`) or anything is ineligible, then calls the new storage
  operations `deleteBranch`, `deleteRevision` (with its parent links) and `deleteBlob` and appends one `history.cleanup`
  record. The store port gets these three methods with a default `ws.store.not_supported`; MemoryWorkspaceStore and the
  SQLite adapter implement them with referential checks (SQLite foreign keys stay authoritative). The architecture rule
  `workspace-writes-service-only` is extended to the three delete calls.

Studio: Tools > Storage and cleanup... dialog (report lines, budget level, budget editor, candidate list with checkboxes
and reasons, Preview, Delete selected with confirmation naming the bytes and that backups may keep copies); the window
shows the budget level in the status bar after attach when approaching or over. No migration.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (dialog)
**Storage**: existing tables; deletes only through the new port operations called by the service
**Testing**: `core.workspace_storage_budget_standalone` (memory store): planted dedup oracle (restore adds 0 bytes), growth
sum, thresholds, budget persistence across service re-open, eligibility reasons for each kind of reference, preview ->
cleanup frees exactly the previewed bytes, stale code refused, everything else unchanged (world capture + graph check +
every kept version decodes); the SQLite path in the studio test `test_studio_storage`
(real workspace: cleanup on SQLite, foreign keys intact, integrity report empty, reopen)
**Constraints**: ADR 0008; edit-path row; dependency rule update

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass |
| V Test-first | Pass |
| VI Honest | Pass: compression not claimed; file shrink not claimed |
| VII Privacy | Pass: no prompt or transcript content in reports or records |
| Studio 2.0 | Pass: no implicit deletion; explicit, previewed, person-only cleanup of unaccepted candidates; main history never offered |

## Project Structure

```text
include/midigenesis/workspace/store.h, src/workspace/store.cpp, src/workspace_qt/sqlite_store.cpp (delete ops)
include/midigenesis/workspace/storage_budget.h, src/workspace/storage_budget.cpp
include/midigenesis/workspace/service.h, src/workspace/service.cpp (cleanupCandidates)
docs/architecture/dependency-rules.json (rule pattern), docs/round3/architecture/edit-paths.md, scripts/edit_paths_check.py
src/gui/storage_dialog.{h,cpp}, src/gui/document.{h,cpp}, src/gui/mainwindow.cpp
tests/core_standalone/workspace_storage_budget_check.cpp, tests/workspace_alternatives.cmake, tests/gui/test_studio_storage.cpp
docs/round3/research/mg-389-history-storage-budget.md, sources S802, S803
```

## Thread and transaction boundaries

Report, budget read, eligibility and preview: one read snapshot each. Budget set: one write transaction. Cleanup:
recomputed preview, code check, deletes and record in one write transaction; any failure stores nothing.

## Fixture and oracle

main v1..v4 (v4 restores v2), two candidates by `bass` (one rejected by a reject decision), one candidate promoted
(MG-388), one candidate accepted (content equal to a main version), one candidate named. Oracle: hand-computed blob
sizes from the store's blob stats, expected eligibility per candidate, world capture before/after.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Three delete operations on the port | Explicit cleanup must free space; only the service calls them | Hiding candidates (frees nothing) |
| Confirmation code | The person confirms exactly what was previewed | Re-listing at confirm time (could remove more than shown) |
| No compression | Format change needs a migration and verification design | In-place compression without migration (breaks hash verification) |
