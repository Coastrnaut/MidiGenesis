# Implementation Plan: Every version listed after reopen (MG-2255, AC-1)

**Branch**: `feat/g-workspace` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Add `WorkspaceService::historyFrom(branch, from, limit)` (Qt-free core; the same first-parent walk as `history`, starting
at a given version of the branch, limit 1..1000). `StudioDocument::historyEntries(limit)` gets the default 0 = every
version and pages through `history`/`historyFrom` 1,000 at a time; a positive limit keeps today's behaviour. The Restore
version dialog (src/gui/mainwindow.cpp) already calls `historyEntries()` with the default, so it needs no change.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the document (mg_gui)
**Primary Dependencies**: mg_core (workspace service, Qt-free), mg_gui
**Storage**: SQLite song workspace (unchanged schema; no migration)
**Testing**: Qt test `tests/gui/test_history_reopen.cpp` (offscreen), registered also as
`backlog.cap_0614.ac01_show_revision_across_reopen`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Performance Goals**: listing 1,005 versions under 2 s
**Constraints**: service reads stay bounded (<= 1,000 per read); mainwindow.cpp untouched
**Scale/Scope**: 4 source files, 1 test, 1 cmake block

## Constitution Check

- II Qt-free core: the new read is in the workspace service (mg_core). PASS
- Studio 2.0: one durable service; restore appends a version (MG-386 path). PASS
- V Proportionate verification: one Qt test on a real workspace folder, reopened. PASS

## Project Structure

```text
include/midigenesis/workspace/service.h, src/workspace/service.cpp   historyFrom
src/gui/document.h, src/gui/document.cpp                             historyEntries(limit = 0): all, paged
tests/gui/test_history_reopen.cpp                                    new Qt test
tests/qt/CMakeLists.txt                                              backlog.cap_0614.ac01_show_revision_across_reopen
```

## Complexity Tracking

None.
