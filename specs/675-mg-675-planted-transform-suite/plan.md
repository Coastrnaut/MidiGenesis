# Implementation Plan: Planted-transform suite

**Branch**: `feat/mg-675-planted-transforms` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/675-mg-675-planted-transform-suite/spec.md` (MG-675, R6-018)

## Summary

A Qt-free mg_core library (analysis module) that plants one transformed occurrence of a top-voice source passage into
a song, deterministically from (song, transform, level, seed), and returns the output song plus a label document that
records what was planted where (schema `midigenesis.r6.planted_labels.v1`, contract in
[contracts/planted-labels.md](contracts/planted-labels.md)). Seven transforms (transpose, re_rhythm, ornament,
inner_voice, reharmonise, fragment, augment) at four size levels from one frozen parameter grid (the grid E04 uses).
A verifier re-derives the expected output from the input and the label and checks the transform relation from the
label's own source notes, so a label that disagrees with the notes is reported. A core test tool regenerates the
planted set of the 24 frozen R6-004 songs (672 plantings), checks determinism, verifies every label, runs the
corruption and refusal cases and compares with the committed golden label files under `tests/r6/transforms/labels/`
(one per song); with `--write` it writes those files.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core only (core score/json/random/time, mgl parser and compiler in the test tool)

**Storage**: committed JSON golden files `tests/r6/transforms/labels/main-NN.json`

**Testing**: CTest `core.r6_transform_suite` (mg_core_tests runner, every preset including the core-only one)

**Target Platform**: Windows x64 (windows-msvc-release, windows-msvc-core-release)

**Project Type**: library (mg_core analysis) plus a test tool

**Performance Goals**: the whole test (672 plantings x 2 runs + verification) under 60 s in Release

**Constraints**: Qt-free, offline, deterministic (integer ticks, portable RandomStream, no floating point in planting)

**Scale/Scope**: 24 songs x 7 transforms x 4 levels = 672 plantings

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets only. PASS.
- II Offline deterministic core: library in mg_core analysis, no Qt, no network; integer arithmetic and the portable
  `RandomStream`; byte-identical reruns are tested. PASS.
- III Modular engines: lives in analysis; does not call any generator, detector or metric (labels by construction). PASS.
- IV MIDI correctness and locks: planting never removes or moves a locked note or chord and never writes into a locked
  track (such places are skipped; no place left gives `transform.no_target`). Pitches stay in 0..127. PASS.
- V Test-first: `core.r6_transform_suite` is registered and fails before the library exists (red phase). PASS.
- VI Honest claims: labels describe construction only; no listening claim. PASS.
- Privacy: labels, golden files and evidence hold musical data, song ids, hashes and repository-relative paths only (spec FR-012).
- VII Provenance: inputs are the MG-659 fixtures (LLM-written plans, recorded in the golden files' header via the
  fixture manifest reference); MIT preserved. PASS.

Post-design re-check: unchanged, PASS.

## Design

### Library (include/midigenesis/analysis/transform_suite.h, src/analysis/transform_suite.cpp)

Namespace `mg::analysis`. Public surface:

- `enum class PlantTransform { Transpose, ReRhythm, Ornament, InnerVoice, Reharmonise, Fragment, Augment }`;
  `plantTransforms()` (list order = frozen seed-list order), `plantTransformName`, `plantTransformFromName`.
- `kPlantedLabelsSchema`, `kPlantedSetSchema`, `kTransformSuiteVersion = 1`, `kPlantLevels = 4`.
- `struct PlantRequest { std::string songId; std::string transform; int level; std::uint64_t seed; }`.
- `struct PlantResult { Composition output; Json label; }`.
- `Result<PlantResult> plantTransform(const Composition& input, const PlantRequest&)`.
- `std::vector<std::string> verifyPlanting(const Composition& input, const Composition& output, const Json& label)`:
  empty = agrees.
- `std::string compositionSha256(const Composition&)` = sha256 of `toJson(c).dump()`.

Algorithm (all integer, seed stream `RandomStream(seed)` with named substreams `source`, `target`, `params`):

1. Validate transform name (`transform.unknown`) and level 1..4 (`transform.bad_level`).
2. Pitched tracks = tracks whose role is not Drums/Percussion and channel is not 9, with at least one note.
   Top voice = first track with role Lead, else the pitched track with the highest mean pitch (ties: lower index).
   Inner voice (inner_voice only) = pitched track that is neither the top voice nor the bass voice (lowest mean pitch,
   ties: lower index); several: the one whose mean is nearest the middle of the lowest and highest track mean (ties:
   lower index); none: `transform.no_inner_voice`.
3. Source candidates = bar-aligned windows of width 1 bar whose top-voice skyline (highest note per onset, onsets
   within the window) has 3..16 notes and is feasible for the transform (ornament: at least `level` notes of duration
   >= ppq/2); when no 1-bar window qualifies, widths 2 and then 4 bars are tried (sparse ambient leads). The `source`
   substream picks one (`below(n)`); none: `transform.no_source`. Source notes are kept with absolute ticks.
4. Transform the motif into relative notes (offset from the window start, duration, pitch, velocity, role) per the
   grid below.
5. Target candidates = bars b whose window [barToTick(b), barToTick(b)+span) does not overlap the source window, ends
   at or before the song end (barToTick(totalBars)), contains no locked note of the target track, the target track is
   not locked, every planted pitch is in 0..127, and (reharmonise) at least one unlocked chord event overlaps the window
   and no locked chord does. The `target` substream picks one; none: `transform.no_target`.
6. Apply: remove target-track notes overlapping the window (recorded), add planted notes (new ids from
   `allocateId()`, `motifId` empty so no detector gets a hint, articulation Normal); reharmonise also replaces the
   chord events in the window (split at the window edges) and moves accompaniment notes (pitched tracks other than the
   target, unlocked, onset in the window) to the nearest pitch of the new chord (ties: lower). Tracks are re-sorted.
7. Build the label (contract) with input and output hashes.

### Frozen parameter grid (generator version 1; the E04 grid)

| Transform | L1 | L2 | L3 | L4 | Seed-chosen detail |
|---|---|---|---|---|---|
| transpose | 2 | 4 | 5 | 7 semitones | direction up/down (`params`) |
| re_rhythm | 1/4 | 2/4 | 3/4 | 4/4 of the inter-onset intervals changed (at least 1) | which IOIs; new IOI from {ppq/2, ppq, 3ppq/2, 2ppq} minus the old value |
| ornament | 1 | 2 | 3 | 4 upper-neighbour graces (+2 semitones, ppq/4 long, main note delayed and shortened by ppq/4) | which eligible notes (duration >= ppq/2) |
| inner_voice | 0 | -10 | -20 | -30 velocity offset from the inner track's median velocity (clamped 1..127); octave shift puts the motif mean nearest the inner track mean | none |
| reharmonise | +9 relative | +4 mediant | +5 subdominant | +6 tritone root shift of every chord in the window; melody copied exactly | none |
| fragment | 3/4 | 2/3 | 1/2 | 1/3 of the notes kept (round half up, at least 2), contiguous | start offset |
| augment | 3/2 | 2 | 5/2 | 3 factor on offsets and durations (floor) | none |

The IOI of note i is start(i+1)-start(i); the last note's IOI is its duration. Re-rhythm sets onsets as the cumulative
sum of the new IOIs and each duration to its new IOI (last note: its new IOI). Every level of one (song, transform)
uses the same frozen seed from `tests/fixtures/r6/main/planted-transform-seeds.json`.

### Verifier

1. Hashes: input hash and output hash equal the label's.
2. Reconstruction: copy the input; remove each `changes.removed_notes` entry (exact match on track id, start,
   duration, pitch, velocity; missing = problem), apply `changes.moved_notes` and `changes.chords_replaced`, add every
   occurrence note to its track; compare every track's note multiset (start, duration, pitch, velocity) and the chord
   list with the output; each difference is a problem (`labelled note missing`, `unlabelled change`).
3. Source: every source note exists in the input's source track.
4. Relation: recomputed from the label's source notes and params only (independent code path, no call into the
   planting functions): transpose (same rhythm, constant shift = semitones), re_rhythm (same pitch sequence, the
   recorded number of IOIs differ), ornament (removing `ornament` notes leaves the source pitch sequence, each grace is
   +2 above the following motif note), inner_voice (same rhythm, constant shift that is a multiple of 12, occurrence
   track differs from the source track), reharmonise (motif notes equal the source shifted in time only; chord roots
   shifted by root_shift), fragment (a contiguous run of `kept_notes` source notes shifted in time), augment
   (offsets and durations scaled by the factor, floor).

### Test tool (tests/core_standalone/r6_transform_suite_check.cpp)

`r6_transform_suite_check <tests/fixtures> <tests/r6/transforms/labels> [--write] [--midi-out DIR]`: compiles each
frozen song with seed 20261203, plants all 28 (transform, level) pairs with the frozen seeds, plants each twice and
compares output JSON and label bytes, verifies every label, compares (or with `--write` writes) the per-song golden
file, runs the corruption cases (pitch, start and track of a planted note in the label; an added unlabelled note in
the output; a wrong `params` value for the relation) and the refusal cases (unknown transform, level 0 and 5, a song
without inner voice, a song without a source passage, a song too short for any target), checks the seed is used
(two seeds give different source or target on at least one song), and prints `r6_transform_suite_check: OK`.
`--midi-out` writes each output as SMF for experiment use (not used by the test).

### Files

- include/midigenesis/analysis/transform_suite.h, src/analysis/transform_suite.cpp (new, mg_core analysis; the
  module glob picks the source up)
- tests/core_standalone/r6_transform_suite_check.cpp (new), tests/core/CMakeLists.txt (register `core.r6_transform_suite`)
- tests/r6/transforms/README.md, tests/r6/transforms/labels/main-01.json .. main-24.json (golden planted set)
- specs/675-mg-675-planted-transform-suite/contracts/planted-labels.md, contracts/planted-labels.schema.json

## Project Structure

### Documentation (this feature)

```text
specs/675-mg-675-planted-transform-suite/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/planted-labels.md
├── contracts/planted-labels.schema.json
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/transform_suite.h
src/analysis/transform_suite.cpp
tests/core_standalone/r6_transform_suite_check.cpp
tests/core/CMakeLists.txt
tests/r6/transforms/README.md
tests/r6/transforms/labels/main-NN.json
```

**Structure Decision**: single project; library in mg_core analysis, test in the core runner.

## Assumptions

- Songs are compiled from MGL with seed 20261203 (the fixture compile seed of MG-659); the golden file records it.
- The section of an occurrence is the section whose bar range contains the occurrence's first bar (empty string if
  none).
- Bars and beats in labels are 1-based (as `formatPosition`); ticks are absolute from song start at the song's ppq.
- One occurrence per planting; `occurrences` is a list so later features (MG-717 recurrence counts) can add more
  without a schema change.
- A grid or algorithm change bumps `kTransformSuiteVersion` and regenerates the golden files.
- The studio CLI surface (`studio lab plant`) is MG-720; not here.

## Evidence

- `.autonomy/evidence/MG-675/`: named-test log, full Release ctest log, core-release log (command, exit code, log
  sha256, revision).

## Known issues

- SC-005's core-build pass is shown by the lead gate and CI (CLAUDE.md B6: agents never build windows-msvc-core*); the
  test is registered in the core runner, so it runs there unchanged.
- The performance goal (under 60 s) is recorded from the Release test log, not asserted.

- Re-rhythm and augment can make the occurrence span several bars; target windows are bar-aligned, so occurrences
  always start on beat 1. Detectors that assume arbitrary offsets are not exercised by this set (a later feature may
  add off-beat placement as a new generator version).

## Complexity Tracking

None.
