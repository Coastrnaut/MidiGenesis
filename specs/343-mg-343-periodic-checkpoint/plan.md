# Implementation Plan: MG-343 Periodic checkpoint

**Branch**: `worktree-agent-a4960a0418cee0193` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free `mg::ws::CheckpointScheduler` in mg_core: it holds the draft bundle (MG-328 `DraftBundle`) of a branch as
an overlay, marks it dirty on changes, and writes checkpoints through `WorkspaceService::checkpoint` (reason timer when
dirty and the interval passed since the last attempt; stage, close and manual at once). Reserved AI-outcome keys are
refused; failures are sticky in the scheduler view and reported to the MG-337 `SaveTracker` as failures (never as
saved). The studio document owns one scheduler while attached: `saveDraft` routes through it, a new `setDraftDirty`
marks editor text dirty, a 1 s QTimer ticks it, a stage checkpoint marks the start of the session, the composer
session's persist points are stage checkpoints, and close writes the close checkpoint (completed in MG-345). No schema
change: the checkpoints table and draft blobs exist (MG-319, MG-322).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 Widgets (GUI only)

**Primary Dependencies**: mg_core workspace (service, plan_bridge drafts, durability), mg_gui StudioDocument,
MglEditorPanel, ComposerSessionService, MainWindow

**Storage**: existing `checkpoints` table + draft blobs; no migration

**Testing**: `core.workspace_checkpoint_standalone` (simulated ms: bounds, clean never writes, due at exactly 10 s,
60 s typing = 6 checkpoints, stage/close/manual reasons, failure sticky + dirty kept + paid-work pause, read-only
refusal without pause, reserved keys refused, checkpoints add no versions while the MG-342 autosave stores at 500 ms,
restore of the stored bundle); `test_studio_checkpoint` (Qt, real SQLite workspace: MGL editor text kept by the timer
without Save draft, open stage checkpoint, composer persist = stage, close checkpoint)

**Target Platform**: Windows x64 | **Project Type**: desktop app + Qt-free core | **Performance Goals**: O(1) dirty
marking; <= 1 write per interval | **Constraints**: Qt-free core; no network | **Scale/Scope**: one bundle per branch,
bounded by DraftBundle limits

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline, deterministic core | Pass: injected milliseconds |
| III Modular | Pass: new header; GUI consumes it |
| IV Bounded input | Pass: DraftBundle key/size limits reused |
| V Test-first | Pass: red phase logged first |
| VI Honest | Pass: checkpoint success never reported as "saved" edits; process-level only |
| VII Privacy | Pass: draft text only, no paths/credentials |
| Studio 2.0 durable composition | Pass: no versions from timers; AI results only via MG-339 receipt |

Post-design re-check: pass.

## Interfaces

See [contracts/checkpoint-scheduler.md](contracts/checkpoint-scheduler.md) and [data-model.md](data-model.md).

## Thread and transaction boundaries

The scheduler runs on the thread that owns the store (GUI thread in the attached studio, as MG-327/MG-342). Dirty
marking never touches storage; each write is one `WorkspaceService::checkpoint` transaction (draft blob + checkpoint
row + checkpoint.created event).

## Project Structure

```text
include/midigenesis/workspace/checkpoint_scheduler.h; src/workspace/checkpoint_scheduler.cpp   (new, mg_core)
src/gui/document.{h,cpp}            (scheduler while attached; saveDraft routed; setDraftDirty; stage/close; 1 s tick)
src/gui/mgl_editor.cpp              (text changes mark the mgl.source draft dirty)
src/gui/composer_session.cpp        (persist() writes a stage checkpoint)
src/gui/mainwindow.cpp              (checkpoint interval option; close checkpoint on close)
tests/core_standalone/workspace_checkpoint_check.cpp; tests/workspace_saving.cmake; tests/gui/test_studio_checkpoint.cpp
docs/round3/research/mg-343-periodic-checkpoint.md; sources S642, S643; reuse S640
```

## Complexity Tracking

None.
