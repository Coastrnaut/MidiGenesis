# Implementation Plan: Compare harmonisations of one melody

**Branch**: `feat/b1000-evidence-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One `mg_evidence` command tries the chord-choosing methods on a given melody, keeps the best-fitting try of each and writes one MIDI file per family with a report.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: generator registry, SMF reader and writer, evidence envelope
**Storage**: a new output folder | **Testing**: CTest `evidence.harmonise_families`, `evidence.harmonise_one_family_refused`
**Constraints**: offline; same input gives same bytes; nothing written unless two families gave a result

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Local-first, offline, deterministic | Pass: no connection, same input gives same output |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: planted cases first; written, run deferred to the final test run |
| VI Honest quality claims | Pass: the report says the fit is not a judgement of quality and that the methods do not read the melody |
| VII Provenance, privacy, licence | Pass: no recorded file is changed |

Post-design re-check: unchanged (pass).

## Design

1. Read the song, check the melody track (exists, has notes, no drums) and the limits (at most 64 bars).
2. Choose the methods: registry entries of the categories progression, tonal and graph that give chords, or those named.
   One family only: refused before anything runs.
3. Per method, for seeds S, S+1, ...: run it on the song's bars, key and metre, read the chords it returns, compute the fit.
   Keep the first best one. A refusal keeps its code and text.
4. Fit: walk over the melody notes; for each, add the time in which a chord with that pitch class sounds; divide by the
   sounding time of the melody.
5. Fewer than two families left: refused, nothing written. Otherwise write one file per family (input metre, tempo and key,
   the melody track unchanged, one chord track) and the report.

## Project Structure

```text
tools/evidence/harmonise.cpp                        # new, the command
tools/evidence/commands.h, commands.cpp, CMakeLists.txt   # registration
tests/evidence/harmonise/test_harmonise.cpp         # new, two tests; plants the eight-bar melody
tests/evidence/CMakeLists.txt                       # + the test program
tests/test-audit.tsv                                # + two rows
```

**Structure Decision**: format in [contracts/harmonise-compare.md](contracts/harmonise-compare.md); no data-model.md.

## Complexity Tracking

None.
