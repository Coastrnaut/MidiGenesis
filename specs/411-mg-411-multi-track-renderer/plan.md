# Implementation Plan: MG-411 Multi-track renderer

**Branch**: `worktree-agent-a3091436b3dde4677` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The MG-407 draw list already draws context layers (Ghost) and the active layer (Active). MG-411 makes the multi-track
result correct and provable: (1) a per-track batch barrier in the draw-list builder so stacking always follows layer
order even when two tracks share a style; (2) a Qt-free note-identity API over a draw list (`drawnNotes`,
`topDrawnNoteAt`, `drawnNotesText`) that reports note ID, track ID, layer, rectangle and paint order; (3) a committed
scene fixture (`tests/fixtures/pianoroll/multitrack_drawn_notes.txt`) compared byte for byte; (4) an offscreen pixel
fixture in the raster test comparing sampled pixels with the expected composited colour of the front-most note;
(5) `LayeredRollWidget::setLayerModel` / `setTrackPalette` so the view consumes the MG-409 layer model and MG-410 palette
without a second copy.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX).

**Primary Dependencies**: mg_core pianoroll module (scene, viewport, draw list, hit test, layers, palette); Qt 6 Widgets
for the raster widget only.

**Storage**: none. The scene fixture is a committed test file.

**Testing**: new Qt-free `core.pianoroll_multitrack` (fixture, identity, barrier, front-most vs hit test, determinism,
hidden layers, empty song); `test_layered_roll_raster` gains `multiTrackPixelFixture` and `widgetUsesLayerModel`.

**Target Platform**: Windows x64; offscreen QImage rendering in tests (no screen capture claimed).

**Project Type**: core library extension + Qt view detail.

**Performance Goals**: identity extraction O(rects); `topDrawnNoteAt` O(rects) (test/inspection use, not per paint).
Batch count bounded by tracks x styles.

**Constraints**: draw command log format (MG-407 digest) unchanged; mg_core stays Qt/network-free.

**Scale/Scope**: fixture of 4 tracks, about 24 notes; random property check over 2,000 notes / 8 tracks.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free, deterministic core | Pass: identity and fixtures are mg_core; drawing is a pure function. |
| V Test-first | Pass: red-phase log before implementation; committed fixture plus independent pixel oracle. |
| VI Honest claims | Pass: offscreen raster pixels only; no screenshot of the running app, no perf claim. |
| VII Provenance | Pass: S501 (new) and S426 paraphrased. |
| Studio 2.0 | Pass: no mutation path in this feature; song untouched by applying layers. |

Post-design re-check: pass.

## Project Structure

```text
specs/411-mg-411-multi-track-renderer/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/multitrack-render-contract.md
include/midigenesis/pianoroll/drawlist.h, src/pianoroll/drawlist.cpp      # barrier + identity API
src/gui/pianoroll_raster.h/.cpp                                          # setLayerModel, setTrackPalette
tests/core_standalone/pianoroll_multitrack_check.cpp                     # new Qt-free check (+ --write-fixture)
tests/fixtures/pianoroll/multitrack_drawn_notes.txt                      # committed scene fixture
tests/pianoroll.cmake, tests/gui/test_layered_roll_raster.cpp
docs/round3/research/multi-track-renderer.md, docs/research/sources.json, docs/research/source-register.md
```

## Design

- Barrier: `Builder::barrier()` sets `firstOfLayer_ = batches.size()`; `drawLayer` calls it before each track. Batches are
  then unique per (layer, kind, style) within one track's run, and paint order across tracks equals layer order.
- Identity: walk batches in order; every Rects batch in Ghost/Active with `noteId != 0` gives a `DrawnNote` with the
  track from `Scene::findNote`. Paint order = running index. Selection/Label rects are not identities.
- Front-most at pixel: last `DrawnNote` whose rect contains the pixel (half-open). Agreement with
  `hitTest(AllEditable)` with every layer editable, active first, is asserted over all pixels of the fixture view.
- Pixel oracle: expected colour = background (or row colour) composited with every drawn note fill covering the
  pixel in paint order (source-over, ghost alpha), computed in the test from the draw list, then compared with the
  QImage pixel at interior points (2 px away from outlines).
- Fixture regeneration: `pianoroll_multitrack_check --write-fixture <path>` (manual, reviewed diff); CTest only compares.

## Complexity Tracking

None.
