# Implementation Plan: MG-1570 Exact-tick copies, duplicates as one edit, scale fold

**Branch**: `spec/mg-1570-copy-fold` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

US1 adds the missing proof: copy, paste, duplicate and the new Ctrl-drag copy all use the MG-422 clipboard, which already keeps tick offsets. US2 adds a repeated duplicate (one Create edit holding every copy) and a Ctrl-drag copy in the roll gesture. US3 adds a Qt-free scale-row function beside the MG-1503 drum rows and a scale-snap option for drawn and moved pitches.

## Technical Context

**Language/Version**: C++20; Qt-free logic in src/pianoroll (mg_core), the widget in src/gui.
**Primary Dependencies**:
- `copyNotes`, `pasteEdit`, `duplicateEdit` (include/midigenesis/pianoroll/clipboard.h:41-71; offsets in clipboard.cpp:57 and 100).
- `LayeredRollWidget::duplicateSelection` and `submitPaste` (src/gui/pianoroll_raster.cpp:1365-1385); Ctrl+D at 1698; note menu at 1879.
- `RollGesture::press` (src/pianoroll/gesture.cpp:77-175): an additive press on a note toggles at once and keeps no press state (166-169).
- `Viewport::rows` and `usedDrumRows` (viewport.h:42-46, drums.h:68-70); `refreshDrumRows` (pianoroll_raster.cpp:524-545).
- `theory::snapToScale` (include/midigenesis/theory/theory.h:33); `Composition::keyChanges` (core/score.h:114-133); scale guides (pianoroll/guides.h).
**Testing**: three studio tests in tests/gui (`mg_studio_tests`), registered as backlog.cap_0201.ac02_copy_keeps_exact_ticks, backlog.cap_0201.ac03_duplicate_phrase_one_undo and backlog.cap_0201.ac06_scale_fold_rows; a Qt-free check tests/core_standalone/pianoroll_scale_rows_check.cpp (core.pianoroll_scale_rows, registered in tests/pianoroll.cmake like lines 111-113).
**Constraints**: no song change from fold or snap; no MGL change; `theory::instrumentForTrack` untouched; plants in tests only.
**Scale/Scope**: about 5 h; split proposed: A = US1 + US2 (3 h), B = US3 (2 h).

## Design

1. `duplicateEdit(song, selection, scope, int times)` (new overload, times 2..64, else `pianoroll.duplicate_count`): one Create edit with copy k at `barToTick(lastBar + 1 + k*span) + inBarOffset + offset`. The old overload stays (times 1).
2. Gesture: an additive press on a selected note enters `State::CopyPressed`. Release without passing `kDragThresholdPx` toggles as today; a move past it starts a copy drag whose preview reads "Copy N notes: ..." (describePreview), and release yields one Create edit of the shifted copies (snapping as a move; with scale snap, pitches snap). An additive press on an unselected note toggles at once as today. This changes when the toggle happens for a selected note (on release, not on press): named as a behaviour change of MG-419.
3. `scaleRows(const Scene&, const LayerOrder&, const Composition&)` in include/midigenesis/pianoroll/guides.h: the pitches 0-127 in any key's scale of the song plus every pitch with a note in a visible track, highest first; empty when the song has no key.
4. Widget: View menu "Fold to scale" and "Snap to scale" (checkable, view settings kept with the drum fold's); `refreshScaleRows` mirrors `refreshDrumRows`; drum view takes precedence. Snap applies in draw and move through `theory::snapToScale` with the key at the note's bar.

## Constitution Check

- mg_core Qt-free (clipboard, gesture, guides). PASS
- Every change is one edit through the normal path (one undo, locks checked). PASS
- View settings never change the song. PASS

## Project Structure

```text
include/midigenesis/pianoroll/clipboard.h, src/pianoroll/clipboard.cpp
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp
include/midigenesis/pianoroll/guides.h, src/pianoroll/guides.cpp
src/gui/pianoroll_raster.cpp (and its header)
tests/core_standalone/pianoroll_scale_rows_check.cpp, tests/pianoroll.cmake
tests/gui/test_mg1570_copy_ticks.cpp, test_mg1570_duplicate.cpp, test_mg1570_scale_fold.cpp, tests/qt/CMakeLists.txt
```
