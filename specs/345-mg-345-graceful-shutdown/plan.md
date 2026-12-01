# Implementation Plan: MG-345 Graceful shutdown

**Branch**: `worktree-agent-a4960a0418cee0193` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free `mg::ws::gracefulShutdown()` (header `shutdown.h`) that runs the close sequence on the store-owning
thread: (1) the host's stop-dispatch hook, (2) `EditAutosave::flush()` (MG-342), (3) for every orchestration session
(`orch::SessionService::list()`), `recoverAfterRestart(id)`, which applies the MG-357 restart rule as recorded system
transitions (running → interrupted, or uncertain with a recorded dispatch intent; the session becomes interrupted; queued
tasks and completed sessions untouched; never dispatches), (4) only if 2 and 3 succeeded, `CheckpointScheduler::close()`
(MG-343). Returns a `ShutdownReport`. Nothing is deleted; read-only services write nothing.

Studio: `StudioDocument::shutdown()` wraps it (attached), `MainWindow::closeEvent` cancels a running composer session
first (stop dispatch), calls it, and on a failure asks the existing close decider (retry / close anyway / cancel); the
legacy recovery journal is cleared only when this window wrote it (`journalWritten_`). `QGuiApplication::commitDataRequest`
(Windows logoff) runs the same non-interactive sequence.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (studio only)

**Primary Dependencies**: mg_core workspace (autosave, checkpoint scheduler, service), orchestration SessionService
(MG-359) and task lifecycle (MG-357); mg_gui StudioDocument, MainWindow, ComposerSessionService

**Storage**: none new (sessions, tasks, events, checkpoints exist); no migration

**Testing**: `core.workspace_shutdown_standalone` (memory store: order of steps via a recording hook; pending edit stored;
session with queued, running and running-with-intent tasks plus a received candidate → interrupted / uncertain / queued
unchanged / candidate and proposal unchanged; transition events; a stand-in sender counter stays at its value; injected
commit failure at the edit or at the close checkpoint → not clean, no close checkpoint, counts of all records unchanged
except what succeeded; refused (locked) edit reported, close still clean; idempotent second call; read-only → nothing
written); `test_studio_shutdown` (Qt, real files: close with pending edit and drafts then reopen; read-only second
window close writes nothing; legacy window that never wrote the journal leaves another window's journal byte-identical;
failure → decider cancel keeps window open; close anyway → no close checkpoint)

**Target Platform**: Windows x64 | **Project Type**: desktop app + Qt-free core | **Constraints**: no network; never
deletes; never resends | **Scale/Scope**: one workspace per window

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: shutdown in mg_core; dispatch stop is a host hook |
| III Modular | Pass: composes MG-342/343/357/359 pieces |
| IV Bounded input | Pass |
| V Test-first | Pass: red phase logged |
| VI Honest | Pass: clean only after the close checkpoint; process-level only |
| VII Privacy | Pass: reasons/counts only |
| Studio 2.0 human control | Pass: nothing resent; uncertain requests wait for the person (MG-341) |

Post-design re-check: pass.

## Interfaces

See [contracts/shutdown.md](contracts/shutdown.md) and [data-model.md](data-model.md).

## Thread and transaction boundaries

Everything runs on the thread that owns the store (GUI thread for the attached studio). Step 2 is one commit transaction,
step 3 one transaction per session (SessionService), step 4 one checkpoint transaction. A failure stops later write
steps (the close checkpoint) but never rolls back earlier successful steps.

## Project Structure

```text
include/midigenesis/workspace/shutdown.h; src/workspace/shutdown.cpp           (new, mg_core; uses mg::orch SessionService)
src/gui/document.{h,cpp}            (shutdown(stopDispatch), journal ownership flag)
src/gui/mainwindow.{h,cpp}          (closeEvent sequence, commitDataRequest, composer cancel)
tests/core_standalone/workspace_shutdown_check.cpp; tests/gui/test_studio_shutdown.cpp; tests/workspace_saving.cmake
docs/round3/research/mg-345-graceful-shutdown.md; sources S646 (WM_QUERYENDSESSION), S647 (QGuiApplication session management)
```

## Complexity Tracking

None. Library layering: mg_core contains both workspace and orchestration, so the workspace shutdown may use
`mg::orch::SessionService` without a new dependency.
