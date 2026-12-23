# Implementation Plan: Controller curves survive the MIDI file (MG-3918)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: `specs/3918-mg-3918-controller-round-trip/spec.md`; parent plan section c of
`specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2/plan.md`.

## Summary

Tests first. One new program, `controller_roundtrip_check`, with two cases selected by an argument.
- `swell` (AC-3): a song with a controller 11 swell, sustain presses, a pitch bend and a chord goes through
  `compositionToSmf(V3)` -> `writeSmf` -> `readSmf` -> `smfToComposition`. Every track's controls (tick, type, a, b, in stored
  order) and its notes (start, pitch, duration, velocity, sorted by start then pitch) must be equal.
- `curve` (AC-4): the test writes a MIDI file with a dense controller 1 curve, imports it, exports it and reads it back. The curve
  must be equal. Then `pianoroll::applyExpressionEdit` redraws one span; after export and read-back, every point outside the span
  is equal and the span holds the redrawn points.
Each case has a planted fault, applied to a copy of the read-back controls before the comparison: `resampled-curve` (keep every
other point of the curve) and `order-swapped` (swap two events at one tick). The comparison must refuse each one. Product code
changes only if a case fails: the writer (src/midi/smf.cpp, `eventOrderRank` and the track writer) or the reader, keeping V1 and V2
unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core only (midi, pianoroll), Qt-free
**Testing**: `controller_roundtrip_check` in mg_core_tests, registered twice: `backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu`
(argument `swell`) and `backlog.cap_0501.ac04_keep_imported_cc_curve_export` (argument `curve`)
**Constraints**: no change to the bytes of songs that already round trip; V1 and V2 behaviour unchanged
**Scale/Scope**: one test program of about 200 lines; product code only on a found gap
**Goldens**: none affected unless a writer fix is needed. In that case, the MIDI pins in tests/core_standalone (production_midi,
tuning_table same_bytes, midi_round_trip) are re-run and must stay equal.

## Design notes

- Track identity after import: the read-back song's tracks follow the file's track order. The test matches them by index and
  compares only tracks that have notes or controls.
- Import adds no controller events of its own: if the importer adds an initial program change or a bank select from the file's
  head, the comparison skips events that the exporter adds on its own (the track's initial program and volume at tick 0, which
  `compositionToSmf` writes from the track settings). The test lists those added events explicitly, so it never ignores a song
  event.
- The edit: `drawEdit(trackId, controllerLane(1), points, scope.token())` over bars 2-3, with the scope focused on that track.

## Constitution Check

- II Offline deterministic core: mg_core only. Pass.
- IV Verified MIDI correctness: real write and read of the bytes, no mocks. Pass.
- V and VI: two named planted faults; product code is touched only when a test fails, so the change set is the evidence. Pass.
Re-checked after design: no change.

## Project Structure

```text
tests/core_standalone/controller_roundtrip_check.cpp      # new
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
src/midi/smf.cpp                                          # only if a case fails
```

## Complexity Tracking

None.
