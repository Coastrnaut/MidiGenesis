# Implementation Plan: Active-track edit latency on a huge score (MG-2500)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free measurement `roll::activeTrackEditTiming(const Composition& song, StableId activeTrack, int warmup, int
iterations, int fullWarmup, int fullIterations)` in src/pianoroll/edit_latency.cpp (new; header
include/midigenesis/pianoroll/edit_latency.h) edits one note of the active track per sample, calls
`Scene::rebuild(edited, previous)` (include/midigenesis/pianoroll/scene.h:98) and records the time and
`reusedTracks()`; it times `Scene::build(edited)` for the full rebuild. The bench (`editLatencyJson`,
src/cli/studio/studio_bench.cpp:289) adds an `active_track_edit` block on `roll::makeStressCase("notes1m")`
(include/midigenesis/pianoroll/stress.h), using its existing timing summary helpers, and honours
`"active_track_edit": false` in `--params` (params schema near line 844). The test calls the measurement directly.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (pianoroll), studio CLI | **Storage**: the bench's own report
| **Testing**: tests/core_standalone/mg2500_active_track_edit_check.cpp (new) in tests/performance.cmake as
`backlog.r8_227.ac01` (RUN_SERIAL, TIMEOUT 900); existing `large_song_path_check` and the bench tests stay | **Target
Platform**: Windows of record, Linux, macOS | **Project Type**: desktop + CLI | **Performance Goals**: sanity bound
250 ms p95 in optimised builds | **Constraints**: no change to Scene, stress fixture or other report fields |
**Scale/Scope**: about 1.5 h

## Constitution Check

Qt-free core PASS; deterministic content, timing labelled host-dependent PASS; no metric, registry or CHART change PASS;
no stored song touched PASS.

## Design notes

- Median and p95 as the bench's existing nearest-rank summary; max = largest sample.
- `comparable` = optimised build (the bench's existing non-Release label); bounds asserted only when comparable.
- Edits cycle through the lead track's notes in song order (pitch +1, folded to 0 above 127); the song copy is edited in
  place between samples, so each rebuild's `previous` is the scene of the prior sample.

## Project Structure

```text
include/midigenesis/pianoroll/edit_latency.h (new), src/pianoroll/edit_latency.cpp (new)
src/cli/studio/studio_bench.cpp                     # active_track_edit block, params flag
tests/core_standalone/mg2500_active_track_edit_check.cpp (new), tests/performance.cmake
docs/cli/README.md#benchmark-reports                # one paragraph for the block
```

## Complexity Tracking

None.
