# Implementation Plan: Whole-song bench with proposal hatching and notes that start off screen (MG-1327)

**Branch**: `feat/spec-ahead-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1327-mg-1327-privacy-provider-performance-bench-operator-guard/spec.md`

**Shared with**: MG-1296 (same files: `include/midigenesis/pianoroll/whole_song_bench.h`,
`src/pianoroll/whole_song_bench.cpp`; its functions and its `backlog.cap_0010.*` tests stay unchanged; this feature only
adds names prefixed `crossing`/`hatched`). MG-1357 (same "performance bench" area in the ledger, but provider transport
timing in src/qt and src/ai; no file, function or test name in common: its names are `TransportTiming*`/`ttfb`, these are
`Hatched*`/`Crossing*`). MG-1295 (another bench in the same area, workspace edit timing; no common file).

## Summary

The Qt-free whole-song bench (MG-1296) gains three additions. (1) `ProductFrameRenderer` takes an optional proposal
overlay: when given, each frame appends `appendProposalOverlay` (MG-406) after the cached draw list, so the hatching is
inside the timed frame. (2) `measureHatchedFrames` times cold plus 20 warm frames (prepare + draw into `PixelBackend`)
for one view, without the click sampling of `measureWholeSong`, and the test prints a row with and a row without the
overlay. (3) `checkCrossingPresence` compares what a frame drew (note rectangles on the Ghost/Active layers via
`drawnNotes`, overlay rectangles by note id) with a reference built by a plain linear scan of every scene item and
every proposal entry against the view rectangle (never `IntervalIndex::query`), for the whole-song view and for 16
windows from `crossingWindows` (16x whole-song zoom, left edges inside the 16 longest notes). Bench helpers make the
song (`withSustainedNotes`: a copy of notes100k plus 16 eight-bar notes) and the proposal (`benchProposalCandidate`:
1,000 added, 1,000 removed, 1,000 changed, seeded). The new check `whole_song_crossing_check` runs the product renderer
(must pass) and a planted start-only culling renderer (must fail with `bench.missing_crossing`).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core only (pianoroll module: `whole_song_bench.h`, `drawlist.h` `drawnNotes`/`DrawList`,
`proposal.h` `diffProposal`/`appendProposalOverlay`/`ProposalDiff`, `scene.h` `Scene::build`, `viewport.h`
`Viewport::noteRect`/`ticksCovering`, `stress.h` `makeStressCase("notes100k")`, `hittest.h` `LayerOrder::fromScene`)

**Storage**: none

**Testing**: `tests/core_standalone/whole_song_crossing_check.cpp` (mg_test_program in mg_core_tests), registered in
tests/core/CMakeLists.txt next to the `backlog.cap_0010.*` rows: `backlog.cap_0041.ac01_whole_song_hatching_crossing_notes`,
`PASS_REGULAR_EXPRESSION "whole_song_crossing_check: OK"`, `TIMEOUT 900`, `RUN_SERIAL TRUE`

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: Qt-free core library (pianoroll module) with a CTest check

**Performance Goals**: 33 ms target printed, not asserted (MG-1296 rule)

**Constraints**: mg_core Qt-free; no I/O, no network, no provider; product draw lists for views without an overlay are
byte-identical (`DrawList::digest()` unchanged); the stress fixture is not changed

**Scale/Scope**: 1 header and 1 source extended, 1 new test file, 1 CTest row, 1 core-step-dropped row if the gate core
filter drops it, 1 honesty-reasons entry

## Constitution Check

- II Local-first, offline, deterministic core: Qt-free, seeded, no I/O. PASS
- IV Verified MIDI/score correctness: the reference is geometry from the song itself. PASS
- V Proportionate verification: one check, one plant, measured on the stated stress scene. PASS
- VI Honest measurement: timing of the full frame with the overlay present; target printed, not claimed on this host. PASS
- VII Privacy: nothing leaves the process. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1327-mg-1327-privacy-provider-performance-bench-operator-guard/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/crossing-bench.md
├── checklists/requirements.md, checklists/bench.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/pianoroll/whole_song_bench.h   # optional overlay on ProductFrameRenderer; HatchedFrameTimes,
                                                   # measureHatchedFrames, crossingWindows, CrossingPresenceReport,
                                                   # checkCrossingPresence, withSustainedNotes, benchProposalCandidate
src/pianoroll/whole_song_bench.cpp                 # implementations
tests/core_standalone/whole_song_crossing_check.cpp  # new check (product pass + start-only culling plant)
tests/core/CMakeLists.txt                          # registration
tests/r6/end_user_paths/honesty-reasons.json       # reviewed entry for the new driver
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row only if the gate core filter drops the test
```

**Structure Decision**: extend the existing bench module; no new library or CLI command.

**GUI**: the Qt studio window's paint path is not timed; a window-path variant is a proposed split (new id, studio
window slot).

## Complexity Tracking

None.
