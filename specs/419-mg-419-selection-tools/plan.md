# Implementation Plan: MG-419 Selection tools

**Branch**: `worktree-agent-ac7c9ba5d07f9f204` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/pianoroll/select.h`, `src/pianoroll/select.cpp`, Qt-free): `SelectMode {Replace, Add,
Toggle}`, `notesInRect` (scene interval index via `Scene::query` over the rectangle's tick span, then exact
`Viewport::noteRect` intersection; editable in-scope only), `notesStartingIn(TickRange)`, `combineSelection`,
`scopeOrder` ((start, pitch, ID)), `stepCursor(CursorStep)`, `resolveIds` (selected + rejections with reasons),
`selectionSummary` (count, tracks, IDs <= 8, text).
Gesture (`gesture.h/.cpp`): `setSelectModifiers(shift, alt)`; a press on empty space starts a Marquee (or Range with
Alt) state - a plain press still clears immediately (MG-413 behaviour) and the release applies Replace; Shift = Add,
Ctrl (`additive`) = Toggle; Shift+press on a note adds it without starting a drag; `marquee()` for the overlay;
keyboard: `stepCursor(scene, step, extend)`, `toggleCursor`, `extendCursorTo(scene, first)`, `clearSelection`,
`selectIds(scene, ids, mode)`, `cursor()`.
Shared selection (`timeline/selection.h/.cpp`): note-ID set `notes()`, `setNotes`, `clearNotes` (view state, same
notification/serial rules).
Qt: `LayeredRollWidget` forwards Shift/Alt, draws the lasso rectangle (dashed, Overlay) and the selection count text
(Label layer, bottom-left), puts the summary in the accessible description and status, keys Ctrl+arrows,
Ctrl+Shift+arrows, Ctrl+Space, Ctrl+Shift+Home/End, Escape clears (checked before nudging). `LayeredRollEditor::
setSharedSelection(tl::SharedSelection*)` publishes the roll selection and adopts shared notes / timeline range notes
(re-entrancy guard; adopted selections are not re-published).

## Technical Context

C++20 MSVC /W4 /WX; Qt 6 Widgets. Tests: `core.pianoroll_selection` (oracle lasso/range over >= 3,000 random
gestures with modes; Shift/Ctrl click; cursor stepping order; keyboard<->mouse equivalence over >= 1,000 targets;
resolveIds reasons; summaries; SharedSelection notes notification; song unchanged) and `test_layered_roll_selection`
(real mouse lasso/range/modifiers, keys, count text drawn and in the accessible description after every step,
shared-selection publish/adopt with the timeline range, existing tests unchanged).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Accessibility | Pass: keyboard equivalents, text count |
| Single shared selection (Round 3 layout) | Pass: notes published to SharedSelection |

## Project Structure

```text
include/midigenesis/pianoroll/select.h, src/pianoroll/select.cpp
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp
include/midigenesis/timeline/selection.h, src/timeline/selection.cpp
src/gui/pianoroll_raster.*, src/gui/pianoroll_edit.*
tests/core_standalone/pianoroll_selection_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_selection.cpp
docs/round3/research/selection-tools.md, sources S566, S567
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
