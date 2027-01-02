# Implementation Plan: The first launch shows the start screen

**Branch**: `feat/specs-done-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done under MG-586 and is on main (89f1c1d619). This plan names the code and the tests.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Where it is**:

| Part | Place |
|---|---|
| When the start screen is shown | `shouldShowStartScreen` in `src/shell/start_screen.cpp`; called by `showStartScreenOnLaunch` in `src/gui/studio_shell.cpp` |
| The words of the provider state | `connectionStateText` in `src/shell/start_screen.cpp` |
| The dialog and its focus | `src/gui/start_screen.cpp` |
| The check | `shownOnLaunchWithAiFocused` in `tests/gui/test_start_screen.cpp` |
| The program's own start | `plainStartShowsTheStartScreen` in `tests/gui/test_studio_own_profile.cpp` |

**Testing**: `test_start_screen`; `test_studio_own_profile` for the start routine.

**Constraints**: offline; both tests use settings of their own and contact no provider.

## Constitution Check

No product, test or build file changes, so no principle is touched. Specs have one home: this folder links to the spec of
MG-586 and copies nothing from it. Passes before and after design.

## Project Structure

Only this folder: spec, plan, research, quickstart, tasks and checklists. No data model (no new data) and no contract of its
own (no command or file format).

## Complexity Tracking

None.
