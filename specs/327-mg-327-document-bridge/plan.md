# Implementation Plan: MG-327 Document bridge

**Branch**: `worktree-agent-adf6eb756eeebc91e` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free `DocumentBridge` to the core workspace module (`include/midigenesis/workspace/document_bridge.h`,
`src/workspace/document_bridge.cpp`). It binds one branch of a `WorkspaceService`, holds the verified head `Snapshot`
(immutable, replaced only after a successful commit or refresh), and turns studio actions into `ChangeRequest`s on the
single compare-and-commit path: `edit()` (manual_edit, or lock_change when the lock summary changes), `approve()`
(approval, base token supplied by the caller and never replaced by the head token), `commitEnvelope()` (generic, for
MG-328 compile and MG-329 workbench), `undo()`/`redo()` (service `restore` with kinds undo/redo over in-session revision
lists) and `refresh()`. The service performs every stale, lock, permission and validation check; the bridge adds none of
its own, so manual edits and approvals share exactly one check path.

`StudioDocument` (src/gui/document.*) gains an attached mode behind the migration flag: `attachWorkspace(dir)` opens
the project lock, the SQLite store (`mg_workspace_qt`), the service and the bridge on the GUI thread. While attached,
`comp()` returns the head snapshot's score; `apply()`, `setComposition()`, `undo()`, `redo()` route through the bridge;
new `approve(score, baseToken, label)` and `revisionToken()` exist in both modes (legacy mode uses an in-memory
sequence token `legacy-<n>` so the composer session's stale check works without a workspace). The composer session
records the document token when a session starts and approves through `approve()`. `MainWindow` gets one separate block:
option `workspaceDir` (command line `--workspace <dir>`) attaches the document after construction.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the studio only
**Primary Dependencies**: mg_core workspace (MG-320 envelope, MG-322 service, MG-326 read models), mg_workspace_qt
(MG-323 SQLite store, MG-325 project lock)
**Storage**: workspace.sqlite through the storage port only (scripts/workspace_access_check.py stays green)
**Testing**: `core.workspace_document_bridge_standalone` (all presets, MemoryWorkspaceStore); Qt test
`test_document_workspace` (SQLite store on a temporary directory, StudioDocument attached mode, composer approval);
existing `test_studio`, `test_composer_session`, `test_composer_workbench`, `test_mgl_editor` unchanged in legacy mode
**Target Platform**: Windows x64
**Performance Goals**: one small write transaction per gesture; no per-mouse-event writes (editors already commit per
completed gesture)
**Constraints**: mg_core no Qt/network; GUI thread owns its store connection (MG-323 thread affinity); legacy mode default
**Scale/Scope**: one branch per document; undo lists bounded to 200 entries like the legacy UndoHistory

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets, no new dependency |
| II Qt-free core | Pass: bridge in mg_core; Qt only in StudioDocument |
| III Modular/optional | Pass: attached mode behind a flag, legacy path unchanged |
| V Test-first | Pass: red build log before implementation |
| VI Honest | Pass: tests are automated; no human evidence claimed |
| VII Privacy | Pass: no paths/credentials stored; reasons are UI labels |
| Studio 2.0 | Pass: single commit path, stale refusal, locks, no competing mutable score in attached mode |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/document_bridge.h     (new, Qt-free)
src/workspace/document_bridge.cpp                   (new)
src/gui/document.h, src/gui/document.cpp            (attached mode, approve, revisionToken)
src/gui/composer_session.h/.cpp                     (record base token at start; approve through doc)
src/gui/mainwindow.h/.cpp                           (one block: workspaceDir option)
src/gui/main.cpp                                    (--workspace flag)
src/gui/CMakeLists.txt                              (mg_gui links mg_workspace_qt)
tests/core_standalone/workspace_document_bridge_check.cpp
tests/gui/test_document_workspace.cpp
tests/CMakeLists.txt
docs/round3/research/mg-327-document-bridge.md
```

## Thread and transaction boundaries

- All bridge calls run on the thread that owns the store (the GUI thread in the studio). Each call is at most one
  service transaction (`commit`/`restore` = one BEGIN IMMEDIATE; `refresh` = one read transaction).
- The head snapshot is replaced only after the service reports success, then `changed()` is emitted (publish after
  commit). On any error the previous snapshot stays.
- The WriterQueue/ReadModelPublisher path (MG-324/326) can host the same bridge later; this feature keeps the call
  synchronous because studio gestures are already one-per-completion and the store is local.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Legacy sequence token | Gives the composer session a stale check in both modes | Workspace-only check leaves the legacy stale-overwrite audit item open |
| In-session undo lists of revision ids | Matches QUndoStack semantics (S521) on an append-only history | Rewinding the branch head (rewrites history; forbidden) |
