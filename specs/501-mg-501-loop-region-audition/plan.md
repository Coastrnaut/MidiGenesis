# Implementation Plan: MG-501 Loop region audition

**Branch**: `501-mg-501-loop-region-audition` (worktree branch `worktree-agent-a32b142dbe05b8601`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free planner in `mg_core` (`include/midigenesis/core/loop_region.h`, `src/core/loop_region.cpp`, namespace
`mg::transport` beside the MG-512 transport state): `planLoopRegion(song, fromBar, toBar, leadIn = 1, leadOut = 1)`
validates bars against `totalBars()` and lead counts against `kMaxLeadBars = 8`, clamps the window to bar 1 .. last bar,
takes ticks from `TimeMap::barToTick` (0-based bar index) and seconds from `TimeMap::tickToSeconds` (the conversion the
transport and MG-525 bar steps use), and describes itself in words. The MG-500 `AbAuditionController` gains
`setLoopRegion(...)` (plan on the active side, load it only if not loaded, `setLoop(windowStart, windowEnd)`, seek to the
window start; refused for external output or stale/unloaded audition), `clearLoop()` and `loopRegion()`; the existing
switch already keeps the loop on the same ticks. `AbAuditionPanel` gains from/to/lead-in/lead-out spin boxes and "Loop
these bars" / "Clear loop" buttons; the loop text joins the state line.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: `TimeMap` (barToTick, tickToSeconds, meter map), `Composition::totalBars`, MG-512
`TransportService::setLoop/seek/snapshot`, MG-518 load/render counters, MG-500 controller and panel.

**Storage**: none (session state).

**Testing**: `core.loop_region` (Qt-free): 14-bar fixture (120 -> 90 BPM at bar 9, 3/4 from bar 11) with hand-written
bar starts and seconds for every bar and for windows crossing both changes; clamping at both ends; refusals; the song
bytes unchanged. `test_loop_region_audition` (offscreen, logical transport): loop bounds equal the hand values, position
at the window start, renders and loads unchanged, PCM fingerprint unchanged, loop kept across an A/B switch, a refused
request keeps the loop, clear removes it, inputs unchanged; panel spin boxes and buttons by keyboard.

**Constraints**: no listening claims; Qt-free planning.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free deterministic core | Pass. |
| IV Verified correctness (exact time map) | Pass: hand oracle, exact ticks. |
| VI Honest claims | Pass: LOGICAL/ACTUAL only. |
| VII Provenance | Pass: S884 registered. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/core/loop_region.h, src/core/loop_region.cpp
src/gui/ab_audition_controller.{h,cpp}, src/gui/ab_audition_panel.{h,cpp} (extended)
tests/core_standalone/loop_region_check.cpp, tests/candidate_comparison.cmake, tests/gui/test_loop_region_audition.cpp (RUN_SERIAL)
docs/round3/research/mg-501-loop-region-audition.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Complexity Tracking

None.
