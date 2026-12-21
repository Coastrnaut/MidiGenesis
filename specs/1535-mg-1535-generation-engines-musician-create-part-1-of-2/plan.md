# Implementation Plan: Accompaniment that follows a played part

**Branch**: `feat/g-engines` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`accompanyPlayedPart(played, track, options)` in the Qt-free core beside the MG-1469 harmonizer
(`include/midigenesis/generators/harmonize.h`, `src/generators/harmonize.cpp`; no new source file, so no CMake source
list change). It builds a new song that copies the played song's time map (ticks per quarter, every tempo and meter
change), key, key changes and declared flags; copies the played track unchanged; harmonizes the played notes over the
played bars with `harmonizeMelody` (strong-beat tolerance one sixteenth for played timing); stores the chords; and
adds a chord track (`chordTrackNotes`) and a bass track (each chord's root held for its span). One check program covers
tempo, meter, bar times, harmony, refusals, determinism and a planted fixed-120 accompaniment.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `mg_core` (harmonizer, time map) | **Storage**: none |
**Testing**: `accompany_check` (CTest `backlog.cap_0180.ac01_accompaniment_follows_played_tempo`,
`tests/generators/CMakeLists.txt`, pass text `accompany_check: OK`) | **Target Platform**: Windows x64 of record, Linux
and macOS dev | **Project Type**: library | **Performance Goals**: linear in played notes | **Constraints**:
deterministic, Qt-free | **Scale/Scope**: one played track

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Local-first, deterministic core | Pass: no random draws, no network, Qt-free |
| III. Modular engines | Pass: reuses the harmonizer; no engine changes, fingerprints unchanged |
| IV. MIDI correctness | Pass: timing copied exactly; bar times compared in microseconds |
| V. Proportionate verification | Pass: one targeted check with a planted failure |
| VI. Honest claims | Pass: tempo following means the recorded tempo map; estimation is out of scope, stated |
| VII. Provenance | Pass: original implementation over MG-1469 |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/harmonize.h     AccompanyOptions, AccompanyReport, accompanyPlayedPart
src/generators/harmonize.cpp                   implementation
tests/core_standalone/accompany_check.cpp      new check program
tests/generators/CMakeLists.txt                registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row
```

## Complexity Tracking

None.
