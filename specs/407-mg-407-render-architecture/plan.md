# Implementation Plan: MG-407 Render architecture

**Branch**: `worktree-agent-a7a892f10ec719927` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free piano-roll module to `mg_core` (`src/pianoroll`, `include/midigenesis/pianoroll`) containing an
immutable musical scene (note items with stable note and track IDs, one blocked interval index per track layer), a
viewport transform in integer ticks, pitch rows and integer pixels, hit testing with an active-track-only default,
and a backend-neutral draw list (rectangles, lines, text; style table; layer-ordered, style-batched; clipped to a
bounded drawable range). A `RenderBackend` interface executes a draw list; a Qt-free `RecordingBackend` serves as a
test oracle. On the Qt side (`mg_gui`), `QPainterRollBackend` and `paintDrawList(QPainter&, const DrawList&)`
execute the same list on any `QPaintDevice`; `LayeredRollWidget` (QWidget, raster) displays it. The accelerated
backend is a documented hook only (a `QOpenGLWidget` subclass calling the same `paintDrawList` in `paintGL`, per
S421/S422). `src/gui/editors.cpp` stays unchanged.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6.5+ Widgets/Gui for the raster backend only.

**Primary Dependencies**: mg_core (`Composition`, `TimeMap`, `Result`); Qt6::Gui/Widgets in `mg_gui` only.

**Storage**: none (scene is a derived read model, not persisted; see clarifications).

**Testing**: Qt-free `pianoroll_scene_check` (CTest `core.pianoroll_scene`, every preset incl. core-only);
QtTest `test_layered_roll_raster` in `tests/gui` (offscreen platform).

**Target Platform**: Windows x64; raster paint works under remote desktop (no GPU path).

**Project Type**: native library module + Qt widget.

**Performance Goals**: query examines < 10% of a 100k-note scene for a one-screen window (examined-item counter,
not wall time). Timing targets belong to MG-542..MG-551.

**Constraints**: no Qt in mg_core; integer coordinates; QPainter raster coordinates beyond about ±2^15 are not
guaranteed (S420), so every coordinate is clipped to [-64, extent+64]; no per-note QWidget or QGraphicsItem.

**Scale/Scope**: up to 2,000,000 notes per scene (typed error above).

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: C++20/MSVC/CMake; Qt only in mg_gui. |
| II Qt-free deterministic core | Pass: scene, index, viewport, hit test, draw list, recording backend in mg_core; integer ticks; deterministic draw list. Core-only preset builds and runs `core.pianoroll_scene`. |
| III Modular | Pass: new core module, GUI consumes it; dependency direction core <- gui. |
| IV MIDI correctness / locks | Pass: scene is read-only; locked notes/tracks reported non-editable in hit tests. |
| V Test-first | Pass: red-phase log before implementation; brute-force oracle; recording-backend oracle. |
| VI Honest claims | Pass: no GPU or timing claim; accelerated backend documented as not implemented. |
| VII Provenance | Pass: sources S420-S424, S429 registered; original code. |
| Studio 2.0 | Pass: no competing mutable score (read model only); raster fallback is the baseline. |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/407-mg-407-render-architecture/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/pianoroll-render-contract.md
└── checklists/requirements.md, checklists/render.md
docs/round3/research/render-architecture.md     # research notes S420-S424, S429
```

### Source Code (repository root)

```text
include/midigenesis/pianoroll/scene.h      # NoteItem, TickRange, PitchRange, IntervalIndex, TrackItems, Scene
include/midigenesis/pianoroll/viewport.h   # Zoom, Viewport (integer mapping; MG-408 extends)
include/midigenesis/pianoroll/hittest.h    # LayerView, LayerOrder, HitPolicy, HitPart, HitResult, hitTest
include/midigenesis/pianoroll/drawlist.h   # Rgba, DrawStyle, commands, DrawBatch, DrawList, RenderTheme,
                                           # buildDrawList, RenderBackend, RecordingBackend, execute
src/pianoroll/{scene,viewport,hittest,drawlist}.cpp
src/CMakeLists.txt                         # add "pianoroll" to MG_CORE_MODULES
src/gui/pianoroll_raster.{h,cpp}           # QPainterRollBackend, paintDrawList, LayeredRollWidget
tests/core_standalone/pianoroll_scene_check.cpp
tests/pianoroll.cmake                      # included from tests/CMakeLists.txt
tests/gui/test_layered_roll_raster.cpp
```

**Structure Decision**: a new `pianoroll` module inside `mg_core` (globbed like the other core modules) keeps the
Qt-free proof automatic (the existing link check and core-only preset). Tests are registered in a separate
`tests/pianoroll.cmake` to avoid conflicts with parallel agents editing `tests/CMakeLists.txt`.

## Thread and transaction boundaries

- Scene build: pure function of a `Composition` snapshot; may run on any thread; result immutable, shared by
  `std::shared_ptr<const Scene>`.
- Paint and hit testing: UI thread; no mutation; no allocation per note beyond the draw list vectors.
- Edits: not part of this feature; the widget emits no edits. Future edits go through the workspace commit path
  (MG-317+); one gesture = one commit, drag state transient.

## Proof of "same scene drives raster and optional accelerated paint"

1. `buildDrawList` is deterministic (digest equality across two builds).
2. `execute(list, RecordingBackend)` and `paintDrawList` via `QPainterRollBackend` (teeing into a recorder) produce
   the same command log.
3. `paintDrawList` on a `QImage` and on a `QPicture` replayed into a second `QImage` give identical pixels: the paint
   routine depends only on `QPainter`, which is what a `QOpenGLWidget::paintGL` would use (S421, S422).
4. Sampled pixels inside note rectangles equal the style fill; empty cells do not.

## Complexity Tracking

No violations.
