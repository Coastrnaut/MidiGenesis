# Implementation Plan: Each note of a chord keeps its own length in the MIDI export

**Branch**: `feat/w1-g021-export` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Every MIDI export builds its song file from `midi::compositionToSmf`, which writes one note-on and one note-off per score note. A new
mode `chord_lengths` of the existing Qt-free test program `midi_round_trip_check` writes one chord (C4 1920, E4 960, G4 480 ticks)
through the plain conversion, the production export (song and track file) and the bundle export, pairs the raw note events of every
written file itself, and imports the plain file back. If a path evened out the lengths, the writer is fixed; otherwise the feature is
the guarding test.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (`midi::compositionToSmf`, `writeSmf`, `readSmf`, `smfToComposition`, `exporter::exportProductionMidi`, `exporter::exportBundle`)
**Storage**: temporary folder of the test
**Testing**: CTest `backlog.cap_0172.ac05_chord_notes_keep_own_durations` (mg_core_tests midi_round_trip_check chord_lengths)
**Target Platform**: Windows x64 record; Linux/macOS development
**Project Type**: library + CLI
**Performance Goals**: n/a (test under 10 s)
**Constraints**: Qt-free; no change to written bytes of existing songs
**Scale/Scope**: one test mode, one registration line

## Constitution Check

- IV Verified MIDI correctness: the test pairs raw events itself instead of trusting the import. PASS
- II deterministic core: no output change. PASS
- V proportionate: one focused test. PASS
Post-design: PASS.

## Project Structure

```text
specs/1521-.../ plan.md research.md data-model.md quickstart.md contracts/chord-lengths.md tasks.md
tests/core_standalone/midi_round_trip_check.cpp   mode chord_lengths
tests/core/CMakeLists.txt                         mg_round_trip_test(backlog.cap_0172.ac05_chord_notes_keep_own_durations ...)
```

**Structure Decision**: existing test program; no product change unless the test fails.

## Complexity Tracking

None.
