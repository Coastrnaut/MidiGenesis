# Implementation Plan: Graded construct planting classes in the one planted-fixture generator

**Branch**: `feat/mg-705-730-metric-verification` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/717-mg-717-graded-construct-planting-classes-in-the-one-pla/spec.md` (MG-717, R6-145)

## Summary

Add nine construct planting classes to the one MG-675 planting library: a new translation unit
`src/analysis/transform_suite_constructs.cpp` declared in the existing header `include/midigenesis/analysis/transform_suite.h`
(`plantConstruct`, `constructNames`, `kConstructLevels = 6`, `kConstructSuiteVersion = 1`). Each class has one planted unit,
an eligibility rule computed on the input and a level rule (fraction `round_half_up(L/5 x eligible)` or, for motif
recurrence, `min(L, eligible)`); the units are chosen by the seeded `RandomStream` and the label (schema
`midigenesis.r6.planted_labels.v1`, `class: construct`) lists them with eligible/planted counts and the input/output
composition hashes. MG-287's `validity::degrade` calls `pitch_order` level 5, whose code path reproduces the old shuffle
exactly. The level set (24 main-set songs x 9 x 6 x 3 seeds = 3,888 plantings) is summarised in
`tests/r6/metamorphic/levels/manifest.json`; `frozen.json` records its sha256 and deviation entries.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), CMake presets

**Primary Dependencies**: mg_core only (core score/random/sha256/json, MGL parser/compiler in the tests). No Qt, no network.

**Storage**: committed fixtures `tests/r6/metamorphic/levels/manifest.json` and `frozen.json` (LF, `-text` in .gitattributes so hashes survive checkout)

**Testing**: CTest `core.r6_construct_levels` (`tests/r6/metamorphic/levels/construct_levels_check.cpp`, `--write <dir>` regenerates manifest and freeze record), `core.r6_construct_levels_labels` (`construct_labels_check.cpp`, recount in the test), `governance.r6_construct_levels_frozen` (`frozen_check.cmake`, cmake -P)

**Target Platform**: Windows x64 (Release; Qt-free core preset built by the gate)

**Project Type**: library extension in mg_core plus tests

**Performance Goals**: full level set regenerated in under 60 s in Release (3,888 plantings)

**Constraints**: deterministic (no clock, no global random state), integer arithmetic; generator sources include no metric/analysis header

**Scale/Scope**: 9 constructs x 6 levels x 3 seeds x 24 songs

## Constitution Check

- Qt-free core: PASS (mg_core only; guarded by `governance.qt_free_core`).
- Offline default: PASS (no provider, no network, 0 USD).
- No copied music: PASS (constructed variants of the repository's own MGL songs).
- Preserve fixture hashes: PASS (MG-287 degradation output unchanged; MG-675 transform labels and goldens untouched).
- C++/CMake tooling only: PASS (manifest written by the C++ test program; check in cmake -P).
- MIT, no attribution: PASS.

## Design

### Construct classes (unit, eligibility on the input, edit)

Common: pitched track = not channel 10 and not drums/percussion role; top voice and bass as MG-675 (lead, else highest
mean pitch; lowest mean pitch). Bar content = notes of pitched tracks starting in the bar, as (track, offset, duration,
pitch, velocity). Selection: the eligible units are put in a seeded order (substream per construct) and the first
`planted` are edited, in ascending unit order.

| construct | unit | eligible | edit |
|---|---|---|---|
| repetition | bar b >= 1 | same length as bar b-1 and content differs from input bar b-1 | replace bar b content with input bar b-1 content |
| loop_form | 4-bar block k >= 1 | complete block, same length as block 0, content differs from block 0 | replace with input block 0 content |
| motif_recurrence | bar b >= 1 | bar 0 top voice has >= 2 notes; bar b same length; top-voice bar b differs from the motif | replace top-voice notes of bar b by the motif; `existing` = bars already equal |
| pitch_order | pitched note in a track (not drums role, not channel 10) with >= 2 notes | all | per track select round_half_up(L/5 x n) positions, shuffle their pitches (Fisher-Yates, main stream); level 5 = MG-287 degrade path |
| onset_regularity | pitched note | all | move by +/- ppq/16 ticks (sign seeded; + when the move would go below 0) |
| chord_fit | chord event | has pitch classes | root and pitch classes + 6 semitones, symbol renamed |
| register_separation | bass note (>= 2 pitched tracks) | octave nearest the top-voice mean (same pitch class, 0..127) differs | move it there |
| dynamics | pitched note | velocity differs from the rounded mean pitched velocity | set it to that mean |
| density | top-voice note | duration >= 2 ticks | split into floor(d/2) and the rest (inserted after it) |

Labels: `planted` counts units edited; pitch order also `changed` (notes whose pitch differs) and `selected` (= planted);
motif recurrence also `existing`. Units listed as indices (`units`) on the input.

### Level set and freeze

`manifest.json` (schema `midigenesis.r6.construct_levels.v1`, generator version, seeds 20261203..05, levels 0..5):
one entry per (song, construct) with `input_sha256`, `planted[level][seed]` and `outputs_sha256` (sha256 over the 18
output hashes joined by newlines). Written with `dump(2)` + LF. `frozen.json`: `{schema, manifest_sha256, frozen_on,
deviations: []}`; `--write` updates the manifest and only creates `frozen.json` when it is missing (a change of a frozen
set needs a hand-written deviation entry: date, reason, old, new, e43_reference).

### Tests

- `core.r6_construct_levels`: compile the 24 songs; for every planting: twice identical, level 0 output hash = input
  hash and SMF bytes equal, label fields present; bad construct/level errors; regenerated manifest == committed bytes
  (CRLF tolerant); degrade(c, s) == plantConstruct(pitch_order, 5, s) on the synthetic calibration set and main songs.
- `core.r6_construct_levels_labels`: independent recount per construct from input/output (test code), equals `planted`
  (and `changed`, `existing`), equals the level rule; a planted label defect (planted+1) is caught.
- `governance.r6_construct_levels_frozen`: cmake -P: `file(SHA256 manifest)` equals `manifest_sha256` or the `new` of
  the last deviation entry; the generator sources (`transform_suite.cpp`, `transform_suite_constructs.cpp`) include
  only `midigenesis/analysis/transform_suite.h` from analysis and no header matching metric|evaluation|detector|evaluate.

## Project Structure

```text
include/midigenesis/analysis/transform_suite.h      (declarations added)
src/analysis/transform_suite_constructs.cpp        (new)
src/analysis/metric_validity.cpp                   (degrade -> preset)
tests/r6/metamorphic/levels/{construct_levels_check.cpp, construct_labels_check.cpp, frozen_check.cmake, manifest.json, frozen.json}
tests/core/CMakeLists.txt, tests/governance/CMakeLists.txt, .gitattributes
```

## Complexity Tracking

None.

## Known issues / reversible decisions

- `studio validity levels` is deferred (spec Assumptions); the library and the `--write` mode give access.
- Construct label verification lives in the tests (recount), not in `verifyPlanting` (which stays the transform verifier).
- Analyze round 1 (LOW): C1 the 60 s bound is enforced by the CTest TIMEOUT of `core.r6_construct_levels`; I1 the
  pitch-order label writes `selected` (= `planted`) and `changed`.
