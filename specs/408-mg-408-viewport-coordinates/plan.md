# Implementation Plan: MG-408 Viewport coordinates

**Branch**: `worktree-agent-a7a892f10ec719927` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-407 integer viewport (`include/midigenesis/pianoroll/viewport.h`) with the tick domain bound
(2^40), saturation before multiplication, typed validation, scroll clamping, the exact inverse (`pixelSpan`,
`tickAtX`), anchored zoom (`zoomedAt`), and a new Qt-free `grid.h` producing bounded bar/beat lines from the
`TimeMap` (variable meter, exact bar ticks, thinning, beat omission, bar-index overflow guard). The draw list uses
`gridLines`; the scene rejects notes outside 0..2^40. Proof: exhaustive round-trip sweeps against an independent
integer oracle, anchored zoom trials, variable-meter grid checks, and a negative validation suite.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX.

**Primary Dependencies**: mg_core (`TimeMap`, `Result`); no Qt.

**Storage**: none (view state is transient).

**Testing**: Qt-free `pianoroll_viewport_check` (CTest `core.pianoroll_viewport`, every preset); `core.pianoroll_scene`
and `test_layered_roll_raster` re-run as regressions.

**Target Platform**: Windows x64; device-independent pixels (S428).

**Project Type**: core library extension.

**Performance Goals**: grid generation bounded by viewport width (at most width + 2 bar lines and width beat lines).

**Constraints**: no floating point in mapping (S425); int64 intermediates below 2^63; backend coordinates within the
64 px guard band (S420); TimeMap bar indices are `int`, so grids are skipped (flagged) where a bar index could exceed
INT_MAX.

**Scale/Scope**: ticks 0..2^40, zoom num 1..65,536, den 1..16,777,216, extent 0..16,384, row height 1..256.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free deterministic core, integer ticks | Pass: all integer; core-only preset runs the new check. |
| IV Bounded inputs, typed failures | Pass: validation errors, saturation, scene domain rejection. |
| V Test-first | Pass: red-phase log before implementation; independent oracle. |
| VI Honest claims | Pass: exactness proven by tests; no performance claims. |
| VII Provenance | Pass: S420, S424, S425, S428 registered. |

Post-design re-check: pass.

## Project Structure

```text
specs/408-mg-408-viewport-coordinates/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/viewport-contract.md
include/midigenesis/pianoroll/viewport.h   # + kMaxTick, bounds, validate, clampScroll, pixelSpan, tickAtX, zoomedAt
include/midigenesis/pianoroll/grid.h       # GridKind, GridLine, GridLines, gridLines()
src/pianoroll/viewport.cpp, src/pianoroll/grid.cpp
src/pianoroll/drawlist.cpp                 # grid() replaced by gridLines()
src/pianoroll/scene.cpp                    # reject notes outside 0..kMaxTick
tests/core_standalone/pianoroll_viewport_check.cpp, tests/pianoroll.cmake
docs/round3/research/viewport-coordinates.md
```

## Proof of acceptance

- Round trip: for 40+ zooms x 20 scrolls x 2,000 ticks (incl. near 0 and near 2^40): oracle pixel equals `xOfTick`;
  tick in `pixelSpan(xOfTick(t))`; `xOfTick(pixelSpan(x).begin) == x` for non-empty spans; `tickAtX(xOfTick(t)) == t`
  when num >= den; vertical row round trip for all pixel rows.
- Zoom: 1,000 random anchored zooms keep the anchor tick in the anchor span; overview -> detail -> overview restores
  scroll exactly.
- Variable meter: 4/4, 3/4, 7/8, 5/4, 6/8 changes; bar lines equal `barToTick` and `xOfTick`; `tickToBar` of the
  line tick gives the line's bar; counts bounded; thinning and beat omission flags.
- Overflow: negative validation suite; saturation of ticks beyond the domain; draw-list coordinates in the guard band.

## Complexity Tracking

No violations.
