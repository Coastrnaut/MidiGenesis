# Implementation Plan: MG-342 Manual edit autosave

**Branch**: `worktree-agent-a4960a0418cee0193` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free `mg::ws::EditAutosave` scheduler in mg_core that sits between the studio and the MG-327
`DocumentBridge`: completed edits update a pending working copy and a deadline (debounce 500 ms, capped by a 2000 ms
maximum delay); previews are a separate transient slot that is never stored; `tick(nowMs)` / `flush()` commit the
pending copy through `DocumentBridge::edit` (the single compare-and-commit path) and drive the MG-337 `SaveTracker`, so
"saved" is reachable only from a successful commit and names the committed head. A pure `saveBadge()` function maps the
tracker view to the badge model. The studio document (attached mode) owns one scheduler plus a single-shot `QTimer`
and flushes before undo, redo, approve, plan compile and export; MainWindow shows the badge (accessible QLabel + Retry
action). Legacy mode and debounce 0 keep current behaviour. No schema change.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 Widgets (GUI only)

**Primary Dependencies**: mg_core workspace (DocumentBridge, SaveTracker), mg_gui StudioDocument / MainWindow

**Storage**: none new: versions through the existing service; no migration

**Testing**: `core.workspace_autosave_standalone` (simulated clock: debounce, burst, max delay, preview 0 writes, badge
oracle vs stored head at every step, failure via `MemoryWorkspaceStore::failNextCommitForTest`, retry, refusal on a
locked track, noop, flush-before-undo); `test_studio_autosave` (Qt GUI test on a real SQLite workspace: QTimer-driven
commit, badge text/accessible name, preview transient, undo flushes)

**Target Platform**: Windows x64

**Project Type**: desktop app + Qt-free core library

**Performance Goals**: scheduling O(1), preview updates O(1) (no storage work)

**Constraints**: Qt-free core; no network; no hardware durability claim

**Scale/Scope**: one document per studio window

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets |
| II Qt-free, offline, deterministic core | Pass: scheduler in mg_core with injected millisecond time |
| III Modular | Pass: new header; GUI consumes it |
| IV Bounded input | Pass: label list bounded (<= 2000 bytes, service limit) |
| V Test-first | Pass: red phase logged before implementation |
| VI Honest | Pass: "saved" only from commit; process-level only |
| VII Privacy | Pass: no paths or credentials in labels/badge |
| Studio 2.0 durable composition | Pass: every commit through the compare-and-commit path; refusals never merged |

Post-design re-check: pass.

## Interfaces

See [contracts/autosave.md](contracts/autosave.md) and [data-model.md](data-model.md).

## Thread and transaction boundaries

`EditAutosave` is used on the thread that owns the bridge's store (the GUI thread in the current attached studio, as
MG-327). Bookkeeping calls never touch storage; only `tick` (when due), `flush` and `retry` call
`DocumentBridge::edit`, which runs one store write transaction. The tracker transitions `beginSave` before and
`finish(result)` after that call, i.e. strictly after the commit.

## Project Structure

```text
include/midigenesis/workspace/autosave.h; src/workspace/autosave.cpp            (new, mg_core)
include/midigenesis/workspace/durability.h; src/workspace/durability.cpp        (SaveTracker::discardPending, additive)
src/gui/document.{h,cpp}                                                         (attached-mode scheduler + QTimer)
src/gui/mainwindow.{h,cpp}                                                       (save badge + Retry, debounce 500 ms)
tests/core_standalone/workspace_autosave_check.cpp; tests/workspace_saving.cmake (new)
tests/gui/test_studio_autosave.cpp                                               (new)
docs/round3/research/mg-342-manual-edit-autosave.md; sources S640, S641; reuse S463
```

## Complexity Tracking

None.
