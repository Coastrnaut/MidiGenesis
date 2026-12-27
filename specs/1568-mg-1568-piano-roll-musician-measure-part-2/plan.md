# Implementation Plan: MG-1568 Fit view fits the selected clip

**Branch**: `spec/mg-1568-fit-clip` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function finds the clip the selection lies in (one track, one region of the timeline hierarchy) and its bounds; the roll's X uses it before falling back to the whole song.

## Technical Context

**Language/Version**: C++20; Qt-free logic in src/timeline (mg_core side), the widget in src/gui
**Primary Dependencies**: `LayeredRollWidget::fitSong` / `fitSelection` (src/gui/pianoroll_raster.cpp:1512-1530); `NoteBounds` and `fitBounds` (include/midigenesis/pianoroll/navigation.h:89-96); `tl::Timeline::build`, `regions()`, `regionAt`, `lanes()[].clips` (include/midigenesis/timeline/hierarchy.h:57-100).
**Testing**: Qt-free check tests/core_standalone/pianoroll_clip_fit_check.cpp (registered in tests/pianoroll.cmake like pianoroll_selection_check, lines 119-123) and the ledger test through the roll: tests/gui/test_mg1568_fit_clip.cpp (`mg_studio_tests`), registered as backlog.cap_0200.ac02_fit_selected_clip (offscreen, TIMEOUT 300); existing MG-418 fits in tests/gui/test_layered_roll_tools.cpp stay unchanged.
**Constraints**: view state only; mg_core Qt-free; plant in the test.
**Scale/Scope**: about 1 h.

## Design

1. `std::optional<ClipFit> selectedClip(const Composition& song, const std::vector<NoteTarget>& selection)` (new, in include/midigenesis/timeline/navigation.h beside `tl::fitRange`, since the timeline already depends on the roll and not the other way round): builds the timeline, returns nothing when the selection is empty or spans two tracks or two regions; otherwise the track id, region index, region begin/end and the pitch range of all that track's notes in the region, as `NoteBounds`.
2. `fitSong()` (X): if `selectedClip` gives a clip, `zoomTo(fitBounds(vp_, clipBounds))` and status "Fit clip: <track>, <region>"; with a selection that is not one clip, today's whole-song fit and status "No single clip selected; showing the whole song"; no selection, unchanged. `manualHorizontalNavigation()` stays first (MG-428 follow).
3. A region wider than the widest zoom: `fitBounds` clamps, and the status names that it does not fit, using the existing too-wide wording of the timeline fit.

## Constitution Check

- Qt-free core for the clip lookup; no song change. PASS
- Plant in the test only. PASS

## Project Structure

```text
include/midigenesis/timeline/navigation.h, src/timeline/navigation.cpp
src/gui/pianoroll_raster.cpp
tests/core_standalone/pianoroll_clip_fit_check.cpp, tests/pianoroll.cmake
tests/gui/test_mg1568_fit_clip.cpp, tests/qt/CMakeLists.txt
```
