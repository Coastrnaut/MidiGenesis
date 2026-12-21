# Implementation Plan: Archive import shows progress and can be cancelled (MG-3814)

**Branch**: `feat/g-workspace-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The Qt-free import reports its progress to an optional observer (six named steps, part done, and a "stop" answer), the
way opening a song does (MG-550). The studio runs the import on a worker thread and shows a standard progress window with
Cancel. A stop answer ends the import through the same clean-up that a failure uses, with the code `ws.import.cancelled`.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the window (mg_gui)
**Primary Dependencies**: mg_core (workspace, Qt-free), mg_gui; no new dependency, archive format unchanged
**Storage**: a new song folder; staging folders beside it as today
**Testing**: Qt test `tests/gui/test_archive_import_progress.cpp` (offscreen), with the case registered as
`backlog.cap_0614.ac03_show_archive_import_progress_cancel`; existing `test_studio_backup`, archive and restore core tests
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Performance Goals**: at most one window update per percent; no measurable slow-down of the import
**Constraints**: new parameters have defaults, so every other caller is unchanged; mainwindow.cpp only calls the helper
**Scale/Scope**: 5 core files, 2 new GUI files, 1 changed call, 1 test

## Constitution Check

- II Qt-free core: the observer is a plain function type in mg_core. PASS
- Studio 2.0: no half-written song folder; no competing workspace. PASS
- V Proportionate verification: one test cancels in each step on a real archive. PASS
- Offline: no network. PASS

## Project Structure

```text
include/midigenesis/workspace/import_progress.h, src/workspace/import_progress.cpp   steps, texts, fraction, observer
include/midigenesis/workspace/archive_container.h, src/workspace/archive_container.cpp   extraction reports each megabyte
include/midigenesis/workspace/archive.h, src/workspace/archive.cpp                       inspectArchive takes the observer
include/midigenesis/workspace/restore.h, src/workspace/restore.cpp                       per-version and folder steps
include/midigenesis/workspace/archive_import.h, src/workspace/archive_import.cpp         steps, cancelled result
src/gui/archive_import_progress.h, src/gui/archive_import_progress.cpp                   worker, window, message
src/gui/mainwindow.cpp                                                                   importArchive calls the helper
tests/gui/test_archive_import_progress.cpp, tests/qt/CMakeLists.txt                      test
```

## Complexity Tracking

None.
