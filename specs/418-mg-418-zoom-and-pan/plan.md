# Implementation Plan: MG-418 Zoom and pan

**Branch**: `worktree-agent-ac7c9ba5d07f9f204` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/pianoroll/navigation.h`, `src/pianoroll/navigation.cpp`, Qt-free, integer): exact zoom
ladder (Zoom{1,2^k} and Zoom{3,2^(k+1)} interleaved, 1/2^20 .. 16 px per tick) and row ladder; `nearestZoomIndex`,
`zoomHorizontal(vp, steps, anchorX)` (MG-408 `zoomedAt` + clamp), `zoomVertical(vp, steps, anchorY)` (keeps the
anchor row and the relative offset inside it), `panBy` (clamped, exact), `wheelAction(ctrl, shift, alt)`,
`WheelNavigator` (per-action accumulators; 120 units per notch; 3 rows / 48 px per notch), `fitTicks`,
`fitPitches`, `noteBounds`, `songBounds`, `fitBounds`, `logicalPixel(physical, scaleNum, scaleDen)` (floor).
Qt (`pianoroll_raster.*`): `wheelEvent` -> WheelNavigator with floored logical position; keys Ctrl+=/-,
Ctrl+Shift+=/-, Page Up/Down, Ctrl+Page Up/Down, Z, X; pointer positions floored (`floorPoint`) instead of rounded
for all mouse events; `zoomText()` in the accessible description; `setViewport` emits viewportChanged (keyboard
follows). `fitSelection()`, `fitSong()` public slots.

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Qt 6 Widgets.
**Testing**: `core.pianoroll_navigation` (20,000 random anchored zooms both axes, 10,000 pan round trips, ladder
exactness and monotonicity, wheel accumulation equivalence, fit optimality, simulated scales 1/1.25/1.5/2 with floored
physical positions); `test_layered_roll_navigation` registered four times with `QT_SCALE_FACTOR` 1, 1.25, 1.5, 2
(offscreen; Ctrl/Alt/Shift/plain wheel through real QWheelEvents, keys, fit, keyboard follows, song unchanged).
**Constraints**: Qt-free core; no network/files; existing tests unchanged (floor vs round of integer positions is
identical for integer QTest positions).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Accessibility | Pass: keyboard equivalents, zoom text |
| VI Honest claims | Pass: scale factors are emulated by Qt; no physical monitor claim |

## Project Structure

```text
include/midigenesis/pianoroll/navigation.h, src/pianoroll/navigation.cpp
src/gui/pianoroll_raster.h/.cpp
tests/core_standalone/pianoroll_navigation_check.cpp, tests/pianoroll.cmake
tests/gui/test_layered_roll_navigation.cpp, tests/CMakeLists.txt (extra scale-factor registrations)
docs/round3/research/zoom-and-pan.md, sources S564, S565
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
