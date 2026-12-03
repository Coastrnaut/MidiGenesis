# Implementation Plan: Cross-track album metrics

**Branch**: `feat/mg-630-album-metrics` (spec directory `specs/630-mg-630-cross-track-album-metrics`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/630-mg-630-cross-track-album-metrics/spec.md`

## Summary

Add a Qt-free album metrics module next to the MG-629 album layer. It turns every bible motif into an interval shape,
searches each non-drum track of each produced album track (top note per onset) for the prime, inversion, retrograde
and retrograde-inversion interval sequences at any transposition (rhythm-invariant, rhythm only labelled exact /
scaled / free), attributes hits to the MG-615 played-theme tag, and reports per-motif recurrence across tracks. It
also derives the energy, plan-energy, tempo and density curves over the album order from the MG-629 readings, with
neighbour differences, direction string, peak, trough, range and direction changes. Exposed as
`midigenesis_ws album metrics <dir> [--json]` (read-only). Values are guards/descriptors in a versioned album list.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX)

**Primary Dependencies**: mg_core only (album layer MG-629, MGL parser and motif resolver MG-153, score model)

**Storage**: N/A (recomputed on demand; nothing persisted)

**Testing**: `core.album_metrics` (standalone mg_core test, every preset including core-only), `workspace.album_cli`
extended for the CLI verb

**Target Platform**: Windows x64

**Project Type**: library + CLI

**Performance Goals**: fixture EP measured in well under 1 s; search O(notes x motif length x 4 forms)

**Constraints**: no Qt, no network, no file I/O in the core; deterministic

**Scale/Scope**: up to 16 tracks x 8 motifs (MG-629 limits); score note limit bounds each line

## Constitution Check

- I Native toolchain: MSVC/CMake only. PASS.
- II Local-first deterministic core: pure functions in mg_core; stable ordering (album order, score track order,
  onset order). PASS.
- III Modular/safe integrations: no provider code; nothing contacts a model. PASS.
- IV MIDI correctness: reads the canonical score only; no MIDI writing. PASS.
- V Test-first: `core.album_metrics` and the CLI assertions written first; red-phase log in
  `.autonomy/evidence/MG-630/red-phase.log`. PASS (planned).
- VI Honest quality: every value is a guard or descriptor; no claim of listening or quality. Limitations (chromatic
  only, no ornament tolerance) documented. PASS.
- VII Provenance: reuses the MG-629 fixture EP (research lab's own P0 MGL); the search follows the P0 prototype
  (`docs/lab/ep-pilot/build.py`, `find_motif`). PASS.
- Studio 2.0: read-only; no workspace write, no revision change. PASS.

## Divergence notes

- Predecessor MG-629 is not recorded (branch about to merge); this branch is cut from it. Before the final commit the
  branch merges main.
- The metric catalogue (`metric_registry.cpp`) is per song; the album values live in their own list
  (`mg.album.metrics/1`) so the catalogue, its docs and its pinned counts stay untouched.

## Design

- `include/midigenesis/composer/album_metrics.h`, `src/composer/album_metrics.cpp` (namespace `mg::album`).
  Contract: [contracts/album-metrics.md](contracts/album-metrics.md). Data model: [data-model.md](data-model.md).
- CLI: `src/cli_ws/ws_cli.cpp` `cmdAlbum` gains the read-only verb `metrics`, using `AlbumService::readings` and
  `AlbumService::exportInputs` (scores) - no service change.
- Tests: `tests/core_standalone/album_metrics_check.cpp` (CTest `core.album_metrics`, args the album fixture dir),
  `tests/scripts/album_cli_check.py` extended.
- Thread/transaction boundary: the CLI opens the album read-only and reads one snapshot per track (as `album check`).

## Project Structure

### Documentation (this feature)

```text
specs/630-mg-630-cross-track-album-metrics/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/album-metrics.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/album_metrics.h   (new)
src/composer/album_metrics.cpp                 (new)
src/cli_ws/ws_cli.cpp                          (album metrics verb, usage text)
tests/core_standalone/album_metrics_check.cpp  (new)
tests/CMakeLists.txt                           (core.album_metrics)
tests/scripts/album_cli_check.py               (metrics verb)
```

**Structure Decision**: single project; a new file pair beside the MG-629 album layer keeps the merge with MG-629
follow-ups clean.

## Complexity Tracking

None.
