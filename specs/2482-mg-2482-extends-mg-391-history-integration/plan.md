# Implementation Plan: History keeps a rejected alternate available, and shows the same history after a refresh (extends MG-391)

**Branch**: `feat/r7-g028-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2482-mg-2482-extends-mg-391-history-integration/spec.md`

## Summary

Test-only residual of MG-391. One new Qt test program, `tests/workspace_qt/mg2482_history_alternate.cpp`, runs on real
SQLite song files in a temporary folder and is registered as `backlog.r8_209.ac01` (a rejected alternate stays
available through reopen, later edits, undo/redo, export and import, and is removed only by a confirmed cleanup) and
`backlog.r8_209.ac02` (the history presentation is identical after a reopen, an extended view equals a rebuilt one after a
change, and refused changes leave every view unchanged). No product code changes are planned; a gap found is fixed in
the smallest place and named in the report.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (workspace service, history manifest, version diff, history search, archive, MG-509
reject and retain in orchestration), mg_workspace_qt (SqliteWorkspaceStore), Qt6::Core (temp folder)
**Storage**: SQLite song files in a `QTemporaryDir`
**Testing**: `mg_qt_tests` multi-call runner, CTest names `backlog.r8_209.ac01/ac02`, offscreen, TIMEOUT 300
**Target Platform**: Windows x64 (also builds on Linux/macOS)
**Project Type**: desktop app library tests
**Performance Goals**: each case under 60 s
**Constraints**: offline, no provider, no spend; mg_core stays Qt-free (no change to it); stale approvals, lock checks and
atomic commits unchanged
**Scale/Scope**: 1 test program, 2 cases, 1 CMake block

## Constitution Check

- I (platforms): test is platform-neutral; no `_WIN32`. Pass.
- Qt-free core: no core change. Pass.
- Offline default: no network. Pass.
- History preservation / no silent deletion: the test enforces it. Pass.
- Spec Kit workflow: full skills used. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/2482-mg-2482-extends-mg-391-history-integration/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/history-views.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/workspace_qt/mg2482_history_alternate.cpp   # new: ac01, ac02
tests/qt/CMakeLists.txt                           # registration after the MG-2784 block
```

**Structure Decision**: one new test program in the Qt workspace test folder, beside the MG-391 test, registered as
backlog tests in tests/qt/CMakeLists.txt like the other r8 residuals.

## Design

- Song: one track, a locked first note (LockChange), several edits; an alternative branch, a merge and a restore (as in
  MG-391), named versions.
- Alternate: `saveCandidate` on the main head; `orch::rejectCandidate` with a reason; `candidateDisposition`,
  `rejectedCandidates`, `orch::rejectionOptions` (when present) read the mark.
- Views compared (contract): history manifest JSON text (`historyManifestToJson(...).dump()`), names, branch heads,
  `diffVersions` (alternate vs main; two chosen versions) serialised, and `HistoryIndex::query` for at least 3 queries
  (by branch, by instrument, by author type) as ordered sequence lists.
- Refresh: close and reopen store and service; for the extended view, keep a `HistoryIndex` built before an edit and
  `extend` it, compare with a fresh `build`.
- Planted controls (FR-008, reverted after): (a) `foldFor` in src/orchestration/candidates/candidate_rejection.cpp
  ignores rejection records → ac01 fails on the rejected mark; (b) `HistoryIndex::extend` skips new versions → ac02 fails
  on the extended-equals-rebuilt check.

## Complexity Tracking

None.
