# Implementation Plan: MG-545 Interaction latency

**Branch**: `worktree-agent-a2e7e24cc65b3bdef` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`interaction_latency_bench` (tests/tools, Qt Widgets, links mg_gui) attaches each MG-543 case to a temporary durable
workspace (`StudioDocument::attachWorkspace`), shows the roll (`LayeredRollEditor` + `LayeredRollWidget`, 1200x600,
active track 3, focus scope) and delivers real `QMouseEvent`s with `QCoreApplication::sendEvent` (synchronous dispatch
through `notify()`, S757). Each timed interval ends after `QWidget::repaint()` (synchronous paint). Rows: core hit test
(labelled core, `roll::hitTest` on 10,000 points), click select, drag preview, commit (visible) and durable flush
(`flushAutosave`). Every sample's effect is verified (selection, preview, song change, undo restore). JSON report
`mg.interaction.latency.v1`, checker `scripts/interaction_latency_check.py` with negative fixtures.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Python 3
**Primary Dependencies**: mg_gui, mg_workspace_qt (through StudioDocument), mg_core (`makeStressCase`, `hitTest`,
`summarize`)
**Storage**: temporary workspace directory (QTemporaryDir), removed afterwards
**Testing**: `perf.interaction_latency_checker` (fixtures), `perf.interaction_latency_smoke` (song160, small counts,
offscreen), `perf.interaction_latency_record` (checker on the recorded report)
**Target Platform**: Windows x64 Release, windows platform for the record
**Performance Goals**: none asserted; 100 ms label (S756: 0.1 s feels instantaneous)
**Constraints**: GUI thread only, as in the studio; steady_clock (S755)
**Scale/Scope**: 3 cases x 5 rows x 3 runs

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (tool only) |
| V Test-first | Pass (checker + negatives + red phase first) |
| VI Honest | Pass: real input path, effect checks, OS input/display excluded and named, target labels from data |
| Studio 2.0 durability | Pass: edits go through the editor, document and workspace commit path |
| VII Provenance | Pass: S756, S757 |

## Design

- Points: notes of the active track visible in the view (from `drawnNotes(currentDrawList)`), centre of the note
  rectangle; sorted deterministic order.
- Click select: press + release at the note centre, then `repaint()`; effect: selection == {that note}.
- Drag: press on a note's centre, 25 moves of +3 px right (x) each followed by `repaint()` (each = one preview sample;
  effect: `gesture().dragging()`); release (+`repaint()`) = commit sample (effect: song bytes changed); then
  `flushAutosave` timed = durable sample (effect: revision token sequence +1); then undo + flush untimed (effect: song
  bytes equal the pre-drag bytes).
- Core hit test: 10,000 random points (seeded) with `hitTest(scene, order, vp, x, y, ActiveTrackOnly)`.
- Labels: median of three run p95 <= 100 ms for click/preview/commit; durable flush and core rows carry
  `target_applies: false`.
- CLI: `interaction_latency_bench --out FILE [--runs R] [--clicks N] [--drags D] [--moves M] [--cases a,b]`; exit 0 ok,
  1 effect/run failure, 2 usage, 3 FILE exists.

## Project Structure

```text
tests/tools/interaction_latency_bench.cpp
scripts/interaction_latency_check.py
tests/fixtures/perf/interaction_latency_*.json
tests/perf/interaction_latency_smoke.cmake
tests/performance.cmake
docs/round3/research/interaction-latency.md
.autonomy/evidence/MG-545/
```

## Complexity Tracking

None.
