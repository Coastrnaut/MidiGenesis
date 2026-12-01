# Implementation Plan: MG-430 Large-score indexing

**Branch**: `worktree-agent-a63a7935fad8c7b7e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Inspection: `IntervalIndex` (MG-407) already culls by start window + longest note + block max end; it filters pitch
per item. `Scene::findNote` and `Scene::track` scan linearly: `drawnNotes()` calls `findNote` per drawn rectangle, so a
dense view costs O(visible x notes). `buildDrawList` recomputes background rows and grid lines every frame.
Changes (Qt-free, mg_core):
- `IntervalIndex`: per-block `minPitch`/`maxPitch`; `query` skips a block when its pitch span misses the range (FR-001).
- `Scene`: note ID index (`std::unordered_map<StableId, NoteLoc{uint32 track, uint32 index}>`) and track ID index
  built in `Scene::build`; `findNote`/`track` become O(1) expected (FR-002). Output unchanged (FR-003).
- `include/midigenesis/pianoroll/render_cache.h`, `src/pianoroll/render_cache.cpp`: `GridCacheKey` (width, height,
  scrollX, scrollY, rowHeight, zoom, theme background/rowAlt/gridBar/gridBeat colours, meter-map fingerprint + ppq),
  `GridCache` (capacity 16, LRU, hits/misses/size), `buildDrawListCached(GridCache&, scene, order, vp, theme, tm, sel)`
  = background+grid batches from the cache, notes/labels fresh; identical output to `buildDrawList` (FR-004).
- `include/midigenesis/pianoroll/stress.h`, `src/pianoroll/stress.cpp`: `stressSong(seed, notes=100000, tracks=7,
  bars=160)` deterministic generator (FR-005).
Qt: `LayeredRollWidget` owns a `GridCache` and uses `buildDrawListCached` in `currentDrawList()`.
Measurements: `core.pianoroll_stress` (Qt-free) prints scene build, frame preparation and hit-test distributions and
examined fraction with the host CPU (from `cpuid` brand string on MSVC) and thread count; `roll_render_bench` (MG-429)
measures raster paint on the same fixture. `test_layered_roll_stress` (offscreen) counts child widgets and times one
real paint.

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Qt 6 for the widget test only.
**Testing**: `core.pianoroll_stress`: brute-force oracle for 200 views (draw command equality incl. labels and
selection via digest) and 10,000 hit tests (candidates equal to a full scan), findNote equality for every note,
examined fraction <= 5% at typical zoom, cache equivalence over 2,000 random view sequences with bound and counters,
timings printed (sanity bounds only). Existing suites core.pianoroll_scene/multitrack/ghosts and the GUI raster suites
are regression.
**Performance Goals**: compared to AutoCreator design targets in evidence; not asserted.
**Constraints**: derived data only; memory linear; cache bounded.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass (oracle-based check before the index changes) |
| VI Honest claims | Pass: measured numbers, targets compared not claimed; reference host not designated (owner) |

## Project Structure

```text
include/midigenesis/pianoroll/scene.h, src/pianoroll/scene.cpp              (block pitch span, ID indexes)
include/midigenesis/pianoroll/render_cache.h, src/pianoroll/render_cache.cpp (new)
include/midigenesis/pianoroll/stress.h, src/pianoroll/stress.cpp             (new)
src/gui/pianoroll_raster.h/.cpp                                              (cached draw list)
tests/core_standalone/pianoroll_stress_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_stress.cpp
tools/roll_render_bench.cpp (fixture shared with MG-429), docs/round3/research/large-score-indexing.md; S668, S669
```

Artifacts: [research.md](research.md), [data-model.md](data-model.md), [contracts/indexing-contract.md](contracts/indexing-contract.md), [quickstart.md](quickstart.md).

## Complexity Tracking

None. Post-design re-check: all gates pass.
