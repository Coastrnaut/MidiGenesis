# Implementation Plan: Duplicate a section beside a locked drum track, in a small window

**Branch**: `feat/b1000-studio-edit-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Two test slots: one on the panel alone (locks, preview, history), one in the real window at 1280x720 (reach, fold, commit).

## Technical Context

**Language/Version**: C++20, Qt 6 (QtTest)
**Primary Dependencies**: `SectionEditPanel`, `arrange::previewSectionEdit`, `StudioShell` folding (read only)
**Storage**: N/A
**Testing**: `backlog.mg_2936.ac01_duplicate_with_locked_drums` (slot `duplicateWithLockedDrums` of `test_section_edit_panel`)
and `backlog.mg_2936.ac01_section_panel_at_1280x720` (slot `sectionPanelReachable` of `test_responsive_layout`)
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: desktop application
**Performance Goals**: N/A
**Constraints**: offscreen; no product change except one outdated source remark
**Scale/Scope**: 2 slots

## Constitution Check

*GATE: passed before research and again after design.* Tests only; nothing is contacted; locks are checked, not changed. No
violation.

## Project Structure

```text
tests/gui/test_section_edit_panel.cpp    slot duplicateWithLockedDrums
tests/gui/test_responsive_layout.cpp     slot sectionPanelReachable
tests/qt/CMakeLists.txt                  CTest names
src/gui/section_edit_panel.h             the remark "Not docked yet" is corrected
```

**Structure Decision**: in the two existing programs, which already have the fixtures and the scaled runs.

## Complexity Tracking

None.
