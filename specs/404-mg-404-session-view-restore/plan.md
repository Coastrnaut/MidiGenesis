# Implementation Plan: MG-404 Session view restore

**Branch**: `worktree-agent-af76bc302c08bd6af` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free):
- `include/midigenesis/shell/view_session.h`, `src/shell/view_session.cpp`: `ViewSession` (workspace, level, zoom
  num/den, row height, scroll x/y, inspector, hidden track ids, active track), canonical JSON `encodeViewSession`
  (version 1, at most 4096 bytes, 256 hidden tracks), strict `decodeViewSession` (shell.view.malformed / version /
  out_of_range / too_large; ranges by the MG-408 viewport validator), `viewScopeForBranch`, `reconcileViewSession`.
- Workspace store: `StoreReader::viewPreference(scope, key)` and `StoreTransaction::putViewPreference(scope, key, value,
  at)` (virtual with an "unsupported" default, so wrapping test stores keep compiling); memory store (map) and SQLite
  store (SELECT; INSERT ... ON CONFLICT (scope, key) DO UPDATE, S764) implement them.
- `WorkspaceService::viewPreference` / `setViewPreference`: limits (scope 1..64, key 1..128, value <= 4096 bytes), read-
  only refusal (`ws.service.read_only`), one write transaction with that row only (no revision, event or decision).

Qt:
- `StudioDocument`: signal `projectOpened()` after a successful attach and after `load(path)` (legacy).
- `StudioShell`: `captureViewSession()` (presentation model workspace/level, layered roll viewport, inspector dock
  shown, roll editor layer model hidden/active), `applyViewSession()` (level, workspace, layers, viewport, inspector),
  `restoreViewSession()` on `projectOpened` (attached: service + bridge branch scope; legacy: QSettings
  `viewSession/<sha256(abs path) 16 hex>`; untitled: nothing), `saveViewSession()` on a 1 s single-shot timer after
  view changes and at close (MainWindow close and shell destruction); read-only workspaces never written; failures
  shown as a non-modal status message.

## Technical Context

C++20 /W4 /WX; Qt 6 Widgets in the GUI only. Tests: `core.shell_view_session` (codec, damaged texts, reconcile,
service on the memory store: per-branch scope, limits, read-only, 50 saves without a revision/event/head change);
`test_session_view_restore` (RUN_SERIAL; on-disk SQLite workspace: set view, close, reopen -> restored; revision token
and history length unchanged; legacy .mgproj per file; damaged stored value ignored; read-only second window never
writes; missing tracks dropped). Regression: workspace suites, shell suites, layered roll navigation.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass (codec and service in mg_core; SQLite adapter in workspace_qt as today) |
| V Test-first | Pass |
| VI Honest claims | Pass |
| VII Privacy | Pass (no paths stored; per-file key is a hash; view never exported as music) |
| Studio 2.0 durable workspace | Pass (no competing mutable score; view rows only; read-only respected) |

## Project Structure

```text
include/midigenesis/shell/view_session.h, src/shell/view_session.cpp
include/midigenesis/workspace/{store,service}.h, src/workspace/{store,service}.cpp, src/workspace_qt/sqlite_store.cpp
src/gui/document.{h,cpp}, src/gui/studio_shell.{h,cpp}, src/gui/mainwindow.cpp
tests/core_standalone/shell_view_session_check.cpp, tests/gui/test_session_view_restore.cpp, tests/shell.cmake
docs/round3/ux/session-view-restore.md; docs/round3/research/mg-404-session-view-restore.md; sources S764, S765
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
