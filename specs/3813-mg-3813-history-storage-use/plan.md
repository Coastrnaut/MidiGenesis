# Implementation Plan: What uses storage in a large history (MG-3813)

**Branch**: `feat/g-workspace-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Two pure functions in the Qt-free core turn MG-389's `StorageReport` into a ranked list: `storageConsumers` (every kind of
stored content with its musician name) and `largestVersions`. The Storage and cleanup window shows them in one read-only
list together with the size of the song file and of the backups (from the existing backup status), and carries a permanent
statement above the candidates that a removal cannot be undone. The report, budget, eligibility and removal do not change.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the window (mg_gui)
**Primary Dependencies**: mg_core (workspace, Qt-free), mg_gui; no new dependency
**Storage**: SQLite song workspace, read only here; no schema change
**Testing**: Qt test `tests/gui/test_storage_use.cpp` (offscreen) with the case registered as
`backlog.cap_0614.ac02_show_storage_use_large_history`; existing `test_studio_storage`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Performance Goals**: window opens on 1,005 edits in under 5 s
**Constraints**: mainwindow.cpp untouched; no new window; the CLI is unchanged
**Scale/Scope**: 6 source files, 1 test file, 1 CMake block

## Constitution Check

- II Qt-free core: ranking and names live in mg_core without Qt. PASS
- Studio 2.0: one workspace service; reads only. PASS
- V Proportionate verification: one test on a real song folder with a long history, plus fail checks. PASS
- Accessibility: text, tab order and accessible names; no colour cue. PASS

## Project Structure

```text
include/midigenesis/workspace/storage_budget.h, src/workspace/storage_budget.cpp   storageConsumers, largestVersions
src/gui/storage_dialog.h, src/gui/storage_dialog.cpp                               list, statement, wording
src/gui/document.h, src/gui/document.cpp                                           refreshBackups (reads only)
tests/gui/test_storage_use.cpp                                                     new Qt test
tests/qt/CMakeLists.txt                                                            registration
```

## Complexity Tracking

None.
