# Implementation Plan: Development detector

**Branch**: `feat/mg-680-development-detector` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/680-mg-680-development-detector/spec.md` (MG-680, R6-016)

## Summary

A Qt-free mg_core analysis function that, given a song and a motif (source-passage notes), finds every occurrence of
the motif in the song's top voice, exact or developed, and names its type (`exact`, `reharmonised`, `transposed`,
`augmented`, `diminished`, `re_rhythmed`, `varied`, `fragmented`) with location and size. It lives beside the MG-267
development metrics in `src/analysis/metric_development.cpp` with a public header
`include/midigenesis/analysis/development_detector.h`. The report is JSON (schema
`midigenesis.r6.development_report.v1`, contract in [contracts/development-report.md](contracts/development-report.md)).
The core test `core.r6_development_detector` uses the MG-675 golden planted set as its oracle: it regenerates each
planted song with the MG-675 planting library (checking `output_sha256` against the golden label), runs the detector
with the label's source notes and checks type and location per planted occurrence, plus hand-built scenarios, a
deleted-occurrence negative control, refusals and determinism. No CLI, MCP or Qt change.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core only (core score/json/time; analysis transform_suite and mgl compiler in the test tool)

**Storage**: none (reads the committed golden files `tests/r6/transforms/labels/main-NN.json` and the frozen songs)

**Testing**: CTest `core.r6_development_detector` (mg_core_tests runner; every preset incl. core-only)

**Target Platform**: Windows x64 (windows-msvc-release; the gate also builds windows-msvc-core-release)

**Project Type**: library (mg_core analysis) plus a test tool

**Performance Goals**: whole test under 60 s in Release (about 670 plantings, each one planting + two detector runs)

**Constraints**: Qt-free, offline, deterministic (integer tick arithmetic; no floating point in matching)

**Scale/Scope**: 24 songs x 6 top-voice transforms x 4 levels (minus refusals) positives; inner_voice counted out of scope

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets only. PASS.
- II Offline deterministic core: mg_core analysis, no Qt, no network, no file access in the library; integer matching;
  byte-identical reruns tested. PASS.
- III Modular engines: analysis only; reads a Composition, mutates nothing. PASS.
- IV MIDI correctness and locks: read-only; locks irrelevant. PASS.
- V Test-first: `core.r6_development_detector` is registered and fails before the detector exists. PASS.
- VI Honest claims: the test proves recall on planted developments only; error rates are E04's (SC-005); no listening
  claim. PASS.
- VII Provenance: oracle = MG-675 labels from construction, never this detector. MIT preserved. PASS.
- Privacy: report holds musical data and track names only; no credentials, no paths. PASS.

Post-design re-check: unchanged, PASS.

## Design

### Public surface (`include/midigenesis/analysis/development_detector.h`, namespace `mg::analysis`)

- `kDevelopmentReportSchema = "midigenesis.r6.development_report.v1"`.
- `struct DevelopmentOptions` (FR-004 defaults): `minFragmentNotes = 2`, `onsetToleranceDiv = 4` (tolerance = ppq /
  4, a sixteenth), `maxAddedPerNote = 1`, `stretchMaxDen = 4`, `minStretch = {1,4}`, `maxStretch = {4,1}`, `stretchTickTolerance = 2`.
- `struct DevelopmentOccurrence` with the FR-002 fields.
- `struct DevelopmentReport { int trackIndex; std::string track; std::int64_t trackId; int motifNotes; std::vector<DevelopmentOccurrence> occurrences; }`.
- `Result<DevelopmentReport> detectDevelopments(const Composition&, const std::vector<Note>& motif, const DevelopmentOptions& = {})`.
- `Json developmentReportJson(const DevelopmentReport&, const DevelopmentOptions&)`.
- `std::vector<std::string> developmentTypes()` (the eight names in precedence order).

### Algorithm

1. Validate motif size 3..64 (`development.bad_motif`); sort motif by onset, keep highest pitch per onset.
2. Top voice: first pitched Lead-role track, else the pitched track with the highest mean pitch (ties lower index),
   pitched = not Drums/Percussion role, channel != 9, has notes (the R6-018 rule). None: `development.no_top_voice`.
   Line S = highest note per onset of that track (duration > 0).
3. For every start index i of S, build candidates (each with matched count, type rank, start, end):
   - Full-length (n notes S[i..i+n-1]): intervals equal to the motif's. `semitones` = S[i].pitch - M[0].pitch.
     Relative onset offsets r_k = S[i+k].start - S[i].start, motif q_k likewise. Rhythm equal = all r_k = q_k and all
     durations equal -> exact/reharmonised (semitones 0; chord at each matched onset compared with the chord at the
     motif onset) or transposed. Else stretch: the first reduced fraction num/den (den = 1..stretchMaxDen, then num
     ascending; != 1; inside [minStretch, maxStretch]) with |r_k*den - q_k*num| <= tol*den for every k and the same for
     the end of the last note (tol = stretchTickTolerance, covering integer rounding of planted stretches) ->
     augmented (> 1) / diminished (< 1). Else re_rhythmed.
   - Varied: greedy alignment from S[i] (= M[0] + s for each s fixed by the anchor): for each next motif note k, accept
     S[j] or, when maxAddedPerNote allows, skip up to one added note; matched pitch must equal M[k] + s and the onset
     offset from the anchor within tolerance of q_k; also the added notes count; added >= 1 required. A grace note
     directly before the anchor (within tolerance) counts as an added note and the occurrence starts there.
   - Fragmented: for each motif offset o, the longest m (>= minFragmentNotes, < n) with S[i..i+m-1] matching
     M[o..o+m-1] in intervals and exact rhythm (offsets and durations); only when no full-length/varied candidate.
4. Mark the source: a candidate whose start equals the motif's first onset and type exact is `source: true`.
   Drop every other candidate overlapping the source span [motif first onset, motif end).
5. Resolve overlaps: sort by (matched desc, type rank asc, start asc); greedily keep candidates whose [start, end)
   overlaps no kept one, a loser is listed as an alternative of the first kept occurrence it overlaps (none for the source); output sorted by start.
6. Location: `bar`, `beat` from `TimeMap::positionAt(start)` + 1, `bar_last` from `end - 1`.

### Test tool (`tests/core_standalone/r6_development_detector_check.cpp`)

Args: `<tests/fixtures> <tests/r6/transforms/labels>`. Steps: hand-built scenarios (US1 1..9); for each golden
planted-set file: compile the song (seed 20261203), for each planting label: regenerate with `plantTransform` and the
label's seed, check `output_sha256`, run the detector with `source.notes`; top-voice transforms must yield an occurrence
in the labelled track with start in [start_tick, end_tick) and the mapped type; inner_voice counted out of scope;
refusals skipped. Negative control: delete the planted notes from the output and check that no occurrence starts in
the window. Determinism: JSON dump of two runs identical. Prints counts per transform and
`r6_development_detector_check: OK`. Registered in `tests/core/CMakeLists.txt` as `core.r6_development_detector`.

Files: `include/midigenesis/analysis/development_detector.h` (new), `src/analysis/metric_development.cpp` (extended),
`tests/core_standalone/r6_development_detector_check.cpp` (new), `tests/core/CMakeLists.txt` (registration).

## Assumptions

- The motif is supplied by the caller; automatic motif discovery is out of scope (spec Assumptions).
- Thresholds are the FR-004 defaults, not tuned to the planted set; E04 calibrates.
- Precedence order of types: exact, reharmonised, transposed, augmented, diminished, varied, re_rhythmed, fragmented (varied before re_rhythmed: an embellished occurrence of equal matched length explains shifted onsets better).
- A chord "differs" when the chord symbol sounding at a matched onset differs from the one at the corresponding motif
  onset (no chord at either = equal only if both have none).
- The evidence is the core test log under `.autonomy/evidence/MG-680/`.

## Known issues

- Analyze (MEDIUM U1), resolved in T012: the first full run found 560/574. 14 misses: 2 reharmonise plantings whose shifted chords equal the source chords (relative to the source they are exact), 10 fragment plantings that merge with the unchanged neighbouring notes into the complete source passage (the music then holds a full statement), and 2 fragments found but beaten by a longer chance re-rhythmed pitch match starting one note earlier. Lead decision (reversible): losing overlap candidates are reported as `alternatives`; the test derives the two coincidence cases from the label and the notes only and expects exact/reharmonised there. Result 574/574 (fragment: 10 coincident, 2 via alternatives; reharmonise: 2 coincident). No threshold was tuned.
- Analyze (LOW K1): the preamble asks agents for a core-release build; CLAUDE.md B6 leaves core builds to the lead gate and CI.

## Project Structure

```text
include/midigenesis/analysis/development_detector.h
src/analysis/metric_development.cpp
tests/core_standalone/r6_development_detector_check.cpp
tests/core/CMakeLists.txt
specs/680-mg-680-development-detector/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/
```
