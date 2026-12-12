# Implementation Plan: Keyboard journeys, focus, small window and large font

**Branch**: `round8/mg-1074-1077-taskpaths` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1076-mg-1076-keyboard-journeys-focus-small-window/spec.md`

## Summary

Add one offscreen accessibility test for the G17 paths (`test_access_task_paths`) that drives the MG-1074 and MG-1075
paths with keys only, triggers five focus-loss cases, and checks the critical controls at 1280 x 720 with text size
100/150/200% in every workspace x level; it writes the `midigenesis.access_report/1` JSON. Product changes: a focus
recovery guard in the Studio 2.0 shell (`FocusRecovery`, installed by `StudioShell`) implementing the FR-003/FR-004
rule; the Qt-free critical-control table gains the always-visible G17 controls and a new state-dependent table for
controls that exist only in a state (Export MIDI after a created song, Accept while a proposal is pending); the
context inspector's Lock/Unlock track buttons get Tab focus and accessible names if they lack them.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (`mg::shell` responsive tables), Qt 6 Widgets (mg_gui), existing `FocusNavigator`
(MG-528), `TextScaleController` (MG-535), MG-534 clip scan helper used by the MG-402 test

**Storage**: none (view behaviour); report JSON at `MG_ACCESS_REPORT`

**Testing**: `core.shell_responsive` (existing Qt-free check extended for the new tables, if it exists; else the
check goes into `core.shell_simple`), new `test_access_task_paths` (tests/gui glob, offscreen, RUN_SERIAL, TIMEOUT 600),
and the existing `test_responsive_layout*`, `test_text_scale`, `test_keyboard_journey`, `test_focus_traversal` must stay
green (FR-008)

**Target Platform**: Windows x64 of record; Linux/macOS dev builds use the platform default font (named in the report)

**Project Type**: desktop application plus Qt-free core

**Performance Goals**: 30 layout cells within the 600 s CTest timeout

**Constraints**: key events only; recovery never steals focus from an open modal dialog; no change to the song;
classic shell untouched; the MG-568 failure register untouched

**Scale/Scope**: ~5 product files, one new test, one table extension

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | C++/CMake; test via the tests/gui glob | PASS |
| II Offline, Qt-free core | Critical-control tables stay in mg_core without Qt; nothing contacts a network | PASS |
| V Test-first | The access test is written before the focus guard | PASS |
| VI Honest quality | Report: automated offscreen evidence; assistive technology and manual review "not evaluated" | PASS |
| Studio 2.0 accessibility | Keyboard equivalents for the new paths; existing accessibility suites unchanged | PASS |

## Project Structure

### Documentation (this feature)

```text
specs/1076-mg-1076-keyboard-journeys-focus-small-window/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/access-report.md, contracts/focus-recovery.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/shell/responsive.h, src/shell/responsive.cpp   # criticalControls(Compose) + stateCriticalControls()
src/gui/focus_recovery.h/.cpp                                      # FocusRecovery guard (Studio 2.0 shell)
src/gui/studio_shell.cpp                                           # installs the guard; first-control focus on switch
src/gui/context_inspector.cpp                                      # Lock/Unlock track Tab focus + accessible names
src/CMakeLists.txt                                                 # focus_recovery.cpp in mg_gui
tests/gui/test_access_task_paths.cpp + tests/qt/CMakeLists.txt     # RUN_SERIAL TIMEOUT 600
tests/core_standalone/<responsive check>.cpp                        # table entries
```

**Structure Decision**: rules for which controls are critical stay Qt-free (as MG-402); the focus guard is a view
helper in mg_gui owned by the shell; the test is one window test as the other accessibility suites.

## Complexity Tracking

Not applicable.
