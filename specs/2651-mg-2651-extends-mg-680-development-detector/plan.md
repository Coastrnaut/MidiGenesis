# Implementation Plan: MG-2651 development checks report

**Branch**: `feat/r7-g058-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free checks unit around `detectDevelopments` (MG-680): label check, album trace with false hits within and across
albums, detection error beside a seeded chance baseline, a static claim block, and an inversion class. The detector is
only called.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core analysis (development_detector), core RandomStream ·
**Storage**: N/A · **Testing**: `mg_core_tests mg2651_development_checks_check acNN` → backlog.r8_378.ac01..ac05 ·
**Target Platform**: Windows, Linux, macOS · **Project Type**: library · **Performance Goals**: 50 patterns x songs detector
runs, seconds on 4 short songs · **Constraints**: offline, deterministic, no metric registry change · **Scale/Scope**: albums
of up to tens of songs

## Constitution Check

Qt-free core PASS; deterministic seeded draws PASS (one draw per statement); additive PASS; no quality claim (claim block
static) PASS; owner decision 325 (no CHART metric change) PASS.

## Design decisions

- D1 `checkPlantedLabel(song, motif, label)`: run the detector; candidate findings in the labelled track (by name) whose
  [startTick,endTick) holds the labelled onset (barToTick(bar-1) + (beat-1)*ppq); pick nearest start. Mismatches in fixed
  order: missing | type, locator, semitones, note_change. note_change compares the label's ids with the ids of the track's
  notes starting in the finding's span.
- D2 `traceAlbums(songs, motifAlbum, motif)`: whole hits = occurrences with !source and type != fragmented.
- D3 `detectionError(songs, motif, patterns, seed)`: RandomStream(seed); per pattern, for each note after the first:
  `int step = rng.range(-5, 5);` then pitch = clamp(prev + step). Chance rate = hit pairs / (patterns * songs).
- D4 `developmentChecksJson(..., claim)`: schema `mg.development.checks/1`; claim required non-empty fixture.
- D5 `detectInversions(song, motif)`: mirror; out of range → error; occurrences with class `inverted`.

## Project Structure

```text
include/midigenesis/analysis/development_checks.h   (new)
src/analysis/development_checks.cpp                 (new)
tests/core_standalone/mg2651_development_checks_check.cpp (new)
tests/core/CMakeLists.txt                           (5 registrations)
```

## Complexity Tracking

None.
