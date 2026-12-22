# Implementation Plan: Song edits go on when the worker process is unavailable (MG-1741)

**Branch**: `feat/g-sound-routing` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

What already works (proved by the new test before any change): score edits do not depend on the extension worker; the
document applies, stores and undoes them in-process. What is missing: once an enabled extension's worker stops, the studio
treats the extension as "not enabled" (wrong reason), the Tools command gives no hint, and the Extensions window shows
"disabled". This plan adds a worker state to the extension host, names it in the command, the window and the refusal, and
adds the acceptance test `backlog.cap_0272.ac01_edit_without_worker`.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio only; `mg_core` untouched)
**Primary Dependencies**: existing `mg_qtsupport` (WorkerHost, ExtensionHost), `mg_gui`
**Storage**: none new
**Testing**: QtTest in `mg_studio_tests` (`tests/gui/test_edit_without_worker.cpp`), the real `sample_extension` worker
**Target Platform**: Windows (record), Linux and macOS (CI)
**Project Type**: desktop application
**Performance Goals**: the state is read on menu open; no timer, no polling
**Constraints**: no automatic restart or resend; no new dependency; Qt-free core unchanged
**Scale/Scope**: 3 source files (extensions.h/.cpp, mainwindow.cpp, panels.cpp), 1 new test, CMake test entry

## Constitution Check

- Principle I (Windows primary, platform seams): no platform code. PASS
- Qt-free core: only `src/qt` and `src/gui` change. PASS
- Offline default / no silent fallback, no automatic resend: the studio never restarts the worker (FR-005). PASS
- Accessibility (text, not colour; keyboard route): the remark is in the menu text and status tip; the command keeps its
  menu route Alt+T. No new shortcut, so no Alt clash. PASS
- Tests prove behaviour with real processes; planted faults recorded in quickstart. PASS

## Project Structure

```text
include/midigenesis/qt/extensions.h   # ExtensionHost: workerStopped(), startProblem(), endWorker()
src/qt/extensions.cpp                 # state kept; generate() refuses with extension.worker_unavailable
src/gui/mainwindow.cpp                # Tools menu aboutToShow names the command unavailable; refusal text
src/gui/panels.cpp                    # Extensions window row shows stopped / could-not-start
tests/gui/test_edit_without_worker.cpp
tests/qt/CMakeLists.txt               # backlog.cap_0272.ac01_edit_without_worker
```

**Structure Decision**: extend the existing extension host rather than add a new service; the studio has one worker kind.

## Complexity Tracking

None.
