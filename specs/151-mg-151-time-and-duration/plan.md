# Implementation Plan: MG-151 Time and duration

**Branch**: `worktree-agent-a4e5c2c396632e70f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

`mg::mgl::MusicalTimeline` (built by `buildTimeline(const Document&)`) converts MGL bar/beat positions and
note values to integer ticks with exact `mg::Rational` arithmetic, converts ticks back, and emits the
canonical `mg::TimeMap` (score bar = MGL bar, minus 1 without pickup; pickup = first score bar with a
pickup-length meter; tempos at converted ticks). Timing diagnostics (`mgl.time.*`) cover impossible
positions, inexact values, pickups and meter/PPQ divisibility with JSON paths and source locations.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` — `core/time.h` (`TimeMap`, `Rational`, `Tick`), `core/score.h`, `mgl/ast.h`; tests also use `midi/smf.h`

**Storage**: N/A

**Testing**: `tests/unit/test_mgl_time.cpp` (QtTest, out-of-line slots): conversion tables, exhaustive tick roundtrip (≥100k ticks), grid position roundtrip, score time-map agreement, composition JSON and MIDI roundtrip, manifest `tests/fixtures/mgl/time/cases.json`; Qt-free smoke

**Target Platform**: Windows x64

**Project Type**: library module

**Performance Goals**: 100k-tick roundtrip < 1 s in Debug

**Constraints**: integer/rational only (no floating point in tick math); bars ≤ 1,000,000; int64 overflow impossible within bounds

**Scale/Scope**: ~12 functions, 10 diagnostic codes

## Constitution Check

I PASS; II PASS (integer ticks with explicit tempo/meter maps — exactly the constitution's time model); III PASS; IV PASS (score/MIDI roundtrip proven by tests); V PASS (planned red log); VI PASS; VII PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/timeline.h  # MeterSegment, MusicalTimeline, TimelineResult, buildTimeline
src/mgl/timeline.cpp
tests/unit/test_mgl_time.cpp
tests/fixtures/mgl/time/cases.json  # invalid timing plans -> code@path
tests/core_standalone/mgl_check.cpp # + timeline smoke
```

**Structure Decision**: same `mgl` module.

## Design Notes

- Segments: sorted meter list (bar ≥ 1, default 4/4 at bar 1); each segment caches `startBar`, `startTick`, `ticksPerBar`, `ticksPerBeat = 4·PPQ/den`.
- Pickup: `pickupTicks = value·4·PPQ` (must be integral, `0 < pickupTicks < ticksPerBar(1)`); bar 1 starts at `pickupTicks`; bar 0 beat b ↦ `(b−1)·tpb − (ticksPerBar(1) − pickupTicks)`.
- `positionToTick`: bar ≥ firstBar, ≤ 1,000,000; beat ≥ 1; `(beat−1)·tpb` must be integral and `< ticksPerBar`.
- `tickToPosition`: binary/linear search over segments, beat = 1 + tickInBar/tpb (reduced rational).
- `durationToTicks`: `value·4·PPQ` integral; inexact → hint with `lcm(PPQ, den)`.
- `timeMap()`: `TimeMap(ppq)`; pickup meter `k/d` per clarification; `setMeter(scoreBar, n, d)` per segment; `setTempoMicros(tick, microsFromBpm(bpm))`.
- Validation on build: tempo/meter positions, pickup, theme rhythm exactness, plan end (sum of section bars).

## Complexity Tracking

No violations.
