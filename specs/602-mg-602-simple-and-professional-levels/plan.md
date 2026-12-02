# Implementation Plan: MG-602 Simple and professional levels

**Branch**: `602-mg-602-simple-and-professional-levels` (agent worktree branch) | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free rule `mg::shell::levels` (item facts → minimum level; overrides with reasons) with two run-time tables
generated from the MG-584 catalogue (Simple items and all catalogued items) and `itemVisibleAt(id, level)`. A Qt
`LevelPresenter`, installed once in Studio 2.0 windows, follows `ShellPresentation::viewStateChanged` (after the shell's
own MG-395 layout step) and applies the rule to the view only: hides Professional AI composer and Compare tabs at
Simple, closes Professional docks that are open at that moment and reopens exactly those at Professional, and sets the
level and the rule on registered MG-600 Review hubs (`addReviewHub`). Tests: `core.shell_levels` (the tables equal the
rule over the catalogue, no hidden data, MG-395 Simple defaults inside the Simple set) and `test_levels` (per level in a
real studio window, view-only invariants across every workspace).

## Technical Context

**Language/Version**: C++20, MSVC, /W4 /WX. **Primary Dependencies**: Qt 6 Widgets; mg_core.
**Storage**: none new (MG-395/MG-404 level preference). **Testing**: core check + QtTest offscreen.
**Target Platform**: Windows x64 desktop. **Project Type**: desktop app. **Performance Goals**: none.
**Constraints**: core Qt-free; no network; the MG-395 layout table unchanged; one install line in mainwindow.cpp.
**Scale/Scope**: 217 catalogue items, 101 Simple at generation time (count follows the catalogue).

## Constitution Check

I native: PASS. II Qt-free rule, offline: PASS. III no duplicate authority: the MG-395 layout keeps the defaults; the
presenter only filters what the catalogue marks Professional and the core check proves the Simple defaults agree. PASS.
V test-first with red logs: planned. VI no usability claim: PASS. VII no data leaves: PASS.

## Project Structure

```text
include/midigenesis/shell/levels.h, src/shell/levels.cpp
src/gui/level_presenter.h, src/gui/level_presenter.cpp
src/gui/mainwindow.cpp (install after the Settings window)
tests/core_standalone/shell_levels_check.cpp, tests/gui/test_levels.cpp, tests/round4_workspace.cmake
```

## Complexity Tracking

None.
