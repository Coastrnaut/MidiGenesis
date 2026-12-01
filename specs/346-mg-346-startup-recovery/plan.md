# Implementation Plan: MG-346 Startup recovery

**Branch**: `worktree-agent-a4960a0418cee0193` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Add Qt-free `startup_recovery.h`: `scanRecovery(WorkspaceService&, branch)` is read-only and takes no provider: it reads
the head, the latest checkpoint (with drafts), sessions and their tasks through `orch::SessionService` (list/load), the
pending proposals and the MG-341 pending request decisions, and classifies the previous session as clean, interrupted or
dirty (rules in data-model.md). `recoverSession(service, journal, branch)` is the person's Recover: `RequestJournal::
recover()` (dispatched attempts without a result → uncertain, MG-339) and `SessionService::recoverAfterRestart` for every
active/paused session (running → interrupted/uncertain), then a fresh scan; it never sends. `exportHead(snapshot,
path)` is done in the studio (project file save, refusing existing paths).

Studio: `StudioDocument::attachWorkspace` scans before writing the new session-start marker (MG-343). When the scan
needs attention it asks a recovery decider (MainWindow default: an accessible QMessageBox with Recover / Open read-only
/ Export...; no decider = Recover). Recover runs `recoverSession`; Open read-only re-opens the store read-only (nothing
written); Export writes the head to a new .mgproj (existing path refused) and then opens read-only. The scan is kept on
the document (`recoveryScan()`) so panels can show the next task and pending proposals.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (studio only)

**Primary Dependencies**: mg_core workspace (service, checkpoints, request journal), orchestration SessionService;
mg_gui StudioDocument, MainWindow; mg_workspace_qt SqliteWorkspaceStore (read-only open)

**Storage**: none new; no migration

**Testing**: `core.workspace_recovery_standalone` (memory store: clean after MG-345 close; interrupted after a close
that interrupted tasks; dirty after a simulated stop (stage marker only, running tasks, pending proposal, a dispatched
attempt without result); next task; versions after close → dirty; no checkpoint → clean with note; scan writes nothing
(event/record counts equal); recover marks uncertain/interrupted and keeps score/drafts/proposals; stand-in sender count
unchanged; read-only service: scan works, recover refused); `test_studio_recovery` (Qt, real files: document dropped
without shutdown → reopen offers recovery; Recover shows the same score and drafts and the pending proposal; Open
read-only writes nothing (file hash equal); Export writes a new .mgproj equal to the head and refuses an existing file;
clean close → no prompt)

**Target Platform**: Windows x64 | **Project Type**: desktop app + Qt-free core | **Constraints**: no network; never
deletes; Recover is the default and non-destructive

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: scan/recover in mg_core, no provider parameters |
| III Modular | Pass |
| IV Bounded input | Pass: list limits (200) |
| V Test-first | Pass |
| VI Honest | Pass: simulated stop only; no power-cut claim |
| VII Privacy | Pass: reasons without paths |
| Studio 2.0 human control | Pass: nothing resumes or sends without the person |

Post-design re-check: pass.

## Interfaces

See [contracts/startup-recovery.md](contracts/startup-recovery.md) and [data-model.md](data-model.md).

## Thread and transaction boundaries

All calls run on the store-owning thread. The scan uses read snapshots only (service snapshot/checkpoint reads, one
reader for proposals, SessionService loads, journal pendingDecisions which is read-only). Recover performs the journal
recovery transaction and one transaction per session.

## Project Structure

```text
include/midigenesis/workspace/startup_recovery.h; src/workspace/startup_recovery.cpp   (new, mg_core)
src/gui/document.{h,cpp}     (scan before the stage marker; recovery decider; recover / read-only / export)
src/gui/mainwindow.{h,cpp}   (default decider dialog; status message with the next task)
tests/core_standalone/workspace_recovery_check.cpp; tests/gui/test_studio_recovery.cpp; tests/workspace_saving.cmake
docs/round3/research/mg-346-startup-recovery.md; sources S648, S649 (Windows Application Recovery and Restart)
```

## Complexity Tracking

None.
