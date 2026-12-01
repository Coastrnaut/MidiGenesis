# Implementation Plan: MG-544 Frame budget

**Branch**: `worktree-agent-a2e7e24cc65b3bdef` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`frame_budget_bench` (tests/tools, Qt Gui/Widgets, links mg_gui) drives the real layered roll
(`StudioDocument` + `LayeredRollEditor` + `LayeredRollWidget`, 1200x600, row height 8, active track 3) through the
scroll, zoom and overlay gestures on the MG-543 cases and times visible-frame work per frame on the raster path
(`setViewport` [+ `setPlayhead`] + `QWidget::render` into an image = the widget's own paint path) and on the
accelerated path (`setViewport` + `currentDrawList()` + `paintRollFrame` into an OpenGL FBO + `glFinish`, the
routine `RollGlSurface::paintGL` runs). Three runs after one warm-up pass; JSON report `mg.frame.budget.v1`;
`scripts/frame_budget_check.py` validates reports (fixtures + negatives). No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Python 3 (checker)
**Primary Dependencies**: mg_gui (roll widget, editor, document, `paintRollFrame`, `probeRendering`), mg_core
(`makeStressCase`, `diffProposal`, `proposalLines`, `summarize`, `isSoftwareRenderer`), Qt OpenGL (optional,
`MG_HAVE_QT_OPENGL`)
**Storage**: none (JSON report to a new path; refuses an existing path, exit 3)
**Testing**: `perf.frame_budget_checker` (fixtures), `perf.frame_budget_smoke` (song160 only, 12 frames, offscreen:
accelerated rows "not_available"; checker `--smoke`), `perf.frame_budget_record` (checker on the recorded report)
**Target Platform**: Windows x64 Release; windows platform plugin for the recorded run
**Performance Goals**: none asserted; 16.7 / 33 ms labels computed from median-of-runs p95
**Constraints**: UI-thread work only (as in the studio); timer `std::chrono::steady_clock` (QPC on Windows, S755)
**Scale/Scope**: 3 cases x 3 gestures x 2 paths x 3 runs x 240 frames

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Core Qt-free | Pass: tool only; core unchanged |
| V Test-first | Pass: checker + negative fixtures and red phase before the tool |
| VI Honest measurement | Pass: targets reported met/missed, software GL labelled, reference host and hardware GPU owner-pending |
| VII Provenance | Pass: S754 (RAIL frame budget), S755 (QPC timing) |

## Design

- Gestures (240 frames each): scroll (zoom 1/13, scrollX += 37 px per frame, wraps at song end, scrollY fixed at
  pitch 96 top); zoom (den sequence 4 -> 256 -> 4 geometric, anchored at the view centre, scrollX clamped >= 0);
  overlay (= scroll + proposal preview of ~2% notes: every 50th note of each track changed (pitch +1, velocity -1),
  every 200th removed, 1 added per 200, + 1,000 selected notes of the active track + playing playhead with a 4-bar
  loop moving with the view).
- Row statistic per run via `roll::summarize`; label = median of the three run p95 values compared with 16.7 / 33.
- FR-006: per row the frame-0 draw list is checked for Overlay-layer batches (overlay gesture: must have; others are
  reported) and the accelerated path paints exactly that list (digest recorded per row).
- Report metadata: as MG-542 plus `gl_renderer`, `gl_vendor`, `gl_version`, `software_gl`, `remote_session`.
- CLI: `frame_budget_bench --out FILE [--frames N] [--runs R] [--cases a,b]`; exit 0 ok, 1 failure, 2 usage, 3 FILE exists.

## Project Structure

```text
tests/tools/frame_budget_bench.cpp
scripts/frame_budget_check.py
tests/fixtures/perf/frame_budget_valid.json (+ negative fixtures)
tests/performance.cmake
docs/round3/research/frame-budget.md
.autonomy/evidence/MG-544/
```

## Complexity Tracking

None.
