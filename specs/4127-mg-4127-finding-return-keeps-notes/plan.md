# Implementation Plan: MG-4127 Coming back from a finding keeps the selected notes

**Branch**: `fix/studio-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three small changes, about 1.5 h with tests: the view history place recorded on opening a finding carries the selected
note ids; going back adopts them when the person has chosen nothing new; the roll announces a selection that a scope
change shrank. No song change, no stored data.

## Technical Context

**Language/Version**: C++20. mg_core `mg::shell` (view_history, Qt-free) and the studio GUI (Qt Widgets).
**Testing**: `mg_core_tests view_history_check` (tests/shell.cmake:19-23, core.view_history) and
`mg_studio_tests test_finding_audition` (tests/gui, globbed; registrations in tests/qt/CMakeLists.txt:1473-1480).
**Constraints**: view state only (FR-006); undo and redo unchanged (FR-005).

## Code facts (read on fb5dd0b012)

- include/midigenesis/shell/view_history.h:17-23 `ViewPlace` (active track, zoom, row height, scroll; defaulted ==);
  src/shell/view_history.cpp:6-12 `visit` (an equal place adds nothing), 26-28 `settle` (overwrites the current place).
- src/gui/studio_shell.cpp:2361-2390 `stepView` (sets the active track, restores the viewport, settles);
  2392-2407 `showPlace` (visits `shownPlace()`, sets the finding's track active, scrolls).
- src/pianoroll/gesture.cpp:30-35 `RollGesture::setScope` erases selected notes outside the scope; 499-506 `selectIds`
  resolves ids against the scene and the scope (a deleted note does not resolve).
- src/gui/pianoroll_raster.cpp:844-862 `LayeredRollWidget::setEditScope` (no selection signal after the drop);
  1143-1152 `handle` emits `selectionChanged` for a selection result; 1472-1475 `adoptSelection`.
- src/gui/pianoroll_edit.cpp:94-104: `selectionChanged` -> `publishSelection` -> the shared selection (MG-419).

## Design

1. `ViewPlace` gains `std::vector<StableId> keptNotes` (MG-4127: notes selected when a finding was opened; empty for
   rested places). `operator==` compares the view fields only, so history steps and "the same place" are unchanged.
   `visit` of a place equal to the current one copies a non-empty `keptNotes` onto it; `settle` keeps the current
   place's `keptNotes`.
2. `showPlace`: `auto here = shownPlace(); here.keptNotes = roll_->gesture().selectedIds(); viewHistory_.visit(here);`
3. `stepView`: after the active track and viewport are restored, if `to->keptNotes` is not empty and every note the
   roll now holds is among them, `roll_->adoptSelection(to->keptNotes)` (deleted notes do not resolve; the result is
   announced through `selectionChanged`, so the shared selection follows).
4. `setEditScope`: remember `gesture_.selectedIds()` before `setScope`; when it differs after, set the status text and
   `emit selectionChanged()` (FR-004).

## Constitution Check

- mg_core stays Qt-free (view_history has no Qt). PASS. No provider, no network, no stored field. PASS.
- Replay: nothing stored. PASS. MG-4126 overlap: different lines of studio_shell.cpp (946-950 there, 2361-2407 here).

## Project Structure

```text
include/midigenesis/shell/view_history.h   src/shell/view_history.cpp   tests/core_standalone/view_history_check.cpp
src/gui/studio_shell.cpp                   src/gui/pianoroll_raster.cpp tests/gui/test_finding_audition.cpp
tests/qt/CMakeLists.txt (registration)
```

## Complexity Tracking

None.
