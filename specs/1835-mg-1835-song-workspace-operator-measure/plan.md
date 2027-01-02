# Implementation Plan: Confirmed save time during audition

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core-only change in the save-status model and the autosave (mg_core, Qt-free):
- `SaveView` (include/midigenesis/workspace/durability.h) gains `std::optional<std::int64_t> confirmedAtMs` and
  `confirmDelayMs` (in memory only, like `confirmedByReadBack`).
- `SaveTracker` gains `void confirmedAt(std::int64_t atMs, std::int64_t oldestEditMs)`: only in state Saved; sets both
  fields (delay = at - oldest, never negative). `committed()` and `confirmedFromReadBack()` leave the fields of the
  previous confirmed save until `confirmedAt` replaces them (FR-007); `failed()` keeps them (FR-003).
- `EditAutosave` (include/midigenesis/workspace/autosave.h, src/workspace/autosave.cpp) gains
  `void setClock(std::function<std::int64_t()> nowMs)`. It keeps the completion time of the oldest edit of the batch
  being stored (`firstMs_` copied to a new `inFlightFirstMs_` when `takeDue` hands the job over, and used directly by the
  synchronous `flush`). After each `tracker_->committed(...)` (autosave.cpp:140, :166, :232), when a clock is set, it
  calls `tracker_->confirmedAt(clock(), batchFirstMs)`. With no clock nothing new happens (FR-005).
- `resolveLostSave` (save_resolution.h:39) gets an optional `std::optional<std::int64_t> nowMs = std::nullopt` on
  `LostSaveQuery`; when given, after `confirmedFromReadBack` it calls `confirmedAt(nowMs, nowMs)` (delay 0; the source is
  the existing `confirmedByReadBack` flag) (FR-004).
- `SaveBadge` text unchanged; `saveBadge` copies the two fields into new optional `SaveBadge` fields (FR-006).

Shown in the window (ruling 583, 2026-12-31): `StudioDocument::lastSavedAtMs()` gives the wall-clock moment of the last
save since the opening. The clock that the autosave reads at each confirmed save (`setClock`) also notes the wall-clock
moment. A wall-clock moment derived later from the monotonic clock would be wrong after the computer slept. A version stored
past the autosave (Undo, accept, restore, merge) is recognised by the head: it is another revision than at the opening or at
the last switch of branch, and its `createdAt` is the time. `switchBranch` carries the time over. `MainWindow::updateSaveBadge`
writes the sentence into the tooltip and the accessible description. Test: `tests/gui/test_mg1835_time_shown.cpp`.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core workspace module, `mg::transport::TransportState` (core/transport.h) in the test only
**Storage**: none new (in memory)
**Testing**: Qt-free `tests/core_standalone/save_confirm_time_check.cpp` (`mg_test_program(mg_core_tests ...)`),
registered in `tests/workspace_saving.cmake` as `backlog.cap_0330.ac01_measure_confirmed_save_time_during_a`
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library (mg_core)
**Constraints**: Qt-free; no network; simulated clock; stored songs unchanged
**Scale/Scope**: about 2 h core, 1 h window

## Constitution Check

- mg_core stays Qt-free and network-free. PASS
- Stored projects replay unchanged; no stored field added. PASS
- No provider calls; no silent fallback (the time is simply absent without a clock). PASS
- Song kinds stated (workspace songs). PASS

## Project Structure

```text
include/midigenesis/workspace/durability.h     SaveView fields, SaveTracker::confirmedAt
src/workspace/durability.cpp
include/midigenesis/workspace/autosave.h       setClock, SaveBadge fields
src/workspace/autosave.cpp
include/midigenesis/workspace/save_resolution.h LostSaveQuery::nowMs
src/workspace/save_resolution.cpp
tests/core_standalone/save_confirm_time_check.cpp
tests/workspace_saving.cmake
```

## Complexity Tracking

None.
