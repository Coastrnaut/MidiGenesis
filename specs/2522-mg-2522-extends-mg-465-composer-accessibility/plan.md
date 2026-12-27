# Implementation Plan: MG-2522 Extends MG-465 Composer accessibility

**Branch**: `feat/r7-g114-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three small additions to MG-465's composer accessibility: (1) region-lock words in a note's spoken name and a read-only
item for a fully region-locked note (Qt-free wording in the piano roll core, applied by the roll's accessibility layer);
(2) roll refusals announced through the MG-537 alert center with the selected note and a next step, focus untouched;
(3) refused approval decisions announced, and a keyboard check of the composer tab strip at 320 px.

## Technical Context

**Language/Version**: C++20, Qt 6.11 Widgets (studio), Qt-free core for the wording
**Primary Dependencies**: mg_core pianoroll (accessible_notes), region_locks; studio alert center, layered roll, approval inbox
**Storage**: none (no song or project change)
**Testing**: Qt Test slots in `tests/gui/test_composer_accessibility_ext.cpp`, registered as backlog.r8_249.*
**Target Platform**: Windows x64 (offscreen Qt platform for tests); Linux/macOS build unchanged
**Project Type**: desktop application
**Performance Goals**: name refresh stays linear in visible notes (region locks read once per refresh, at most 256)
**Constraints**: mg_core stays Qt-free; no menu item or shortcut change; MG-465 names byte-identical for other notes
**Scale/Scope**: 4 source files touched, 1 new test file

## Constitution Check

- I (Windows primary, platform seams): no platform code. PASS
- Qt-free core: the lock words are in src/pianoroll (mg_core), plain std::string. PASS
- Offline default / no provider: nothing sent. PASS
- Locks and approvals: read only; the lock checks and decisions stay in the workspace. PASS
- Evidence honesty: no claim about real screen-reader output (MG-540 owner-pending). PASS

## Project Structure

```text
include/midigenesis/pianoroll/accessible_notes.h   + regionLockWords(), RegionLockState
src/pianoroll/accessible_notes.cpp                 + implementation
src/gui/pianoroll_accessible.cpp                   names: append region words; full lock -> read-only item
src/gui/pianoroll_accessible.h                     + describeRollNote(roll, id) for announcements
src/gui/accessible_alerts.h/.cpp                   + AlertKind::Edit (every refusal announced), rollRefusalNextStep()
src/gui/mainwindow.cpp                             connect layered roll editRefused -> alert center
src/gui/approval_inbox_panel.h/.cpp                + signal refused(text) on a refused decision
src/gui/studio_shell.cpp                           connect inbox refused -> alert center (Approval, assertive)
tests/gui/test_composer_accessibility_ext.cpp      slots ac01..ac03 + planted
tests/qt/CMakeLists.txt                            backlog.r8_249.* registration
```

**Structure Decision**: extend existing files; one new test file.

## Complexity Tracking

None.
