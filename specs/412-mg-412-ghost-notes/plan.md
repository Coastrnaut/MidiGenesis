# Implementation Plan: MG-412 Ghost notes

**Branch**: `worktree-agent-a3091436b3dde4677` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

(1) `HitPolicy::Inspect` and `HitCandidate::context` in the Qt-free hit tester: inspection reports every visible layer
(active first, then context front to back) and forces `editable = false` for context candidates; the focus policy
(`ActiveTrackOnly`) keeps returning active-layer candidates only. (2) Ghost options in `RenderTheme`: `dimGhosts`
(default true) and `ghostAlpha` clamped to `kGhostAlphaFloor = 48`. (3) A ghost outline pass: ghost fills are drawn
without outline in `DrawLayer::Ghost`; each ghost's outline (style from the note style hook: Thin, Dashed for locked)
is drawn afterwards in a new `DrawLayer::GhostEdge` (inserted after Ghost), in layer order with per-track runs, before
the Active layer. Proof: new Qt-free `core.pianoroll_ghosts` (random property test over pixels and layer settings,
draw-list ordering, dimming on/off, floor, overlap composite) and a raster pixel check `ghostOverlapOutlines`.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX). **Dependencies**: mg_core pianoroll; Qt 6 only for the raster test.
**Storage**: none. **Testing**: `core.pianoroll_ghosts`; `test_layered_roll_raster::ghostOverlapOutlines`; all MG-407..411 checks.
**Target Platform**: Windows x64. **Performance**: outline pass adds one rect per ghost note (bounded batches).
**Constraints**: MG-411 drawn-note fixture unchanged (identity uses Ghost/Active fill rects only).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass: red-phase log before implementation |
| VI Honest claims | Pass: offscreen pixels; no user-study claim on dimming |
| VII Provenance | Pass: S500 new, S426 |

Post-design re-check: pass.

## Project Structure

```text
specs/412-mg-412-ghost-notes/...
include/midigenesis/pianoroll/hittest.h, src/pianoroll/hittest.cpp      # Inspect policy, context flag
include/midigenesis/pianoroll/drawlist.h, src/pianoroll/drawlist.cpp    # GhostEdge layer, dimGhosts, floor
tests/core_standalone/pianoroll_ghosts_check.cpp, tests/pianoroll.cmake
tests/gui/test_layered_roll_raster.cpp
docs/round3/research/ghost-notes.md, docs/research/sources.json, docs/research/source-register.md
```

## Design notes

- `DrawLayer` becomes Background, Grid, Ghost, GhostEdge, Active, Selection, Overlay, Label (numeric codes of later
  layers shift by one in the recording log; no committed artefact depends on them).
- Ghost fill style = note style with `outline = None`; ghost edge style = `{fill alpha 0, stroke = style.stroke,
  pattern Solid, outline = style.outline}`; edges collected during the ghost loop and emitted after it with a
  barrier per track.
- Dimming: `fill.a = dimGhosts ? max(ghostAlpha, kGhostAlphaFloor) : 255`.
- Active layer drawing unchanged (still fill + outline in one style).

## Complexity Tracking

None.
