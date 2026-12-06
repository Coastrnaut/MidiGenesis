# Implementation Plan: Property-based harness with seeded generation and shrinking

**Branch**: `feat/mg-705-730-metric-verification` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/711-mg-711-property-based-harness-with-seeded-generation-an/spec.md` (MG-711, R6-137)

## Summary

A Qt-free mg_core analysis module (`include/midigenesis/analysis/metamorphic_harness.h`,
`src/analysis/metamorphic_harness.cpp`, namespace `mg::analysis::pbt`) with three parts: (1) a seeded score generator
(splitmix64 case seeds, the portable `RandomStream`, no clock) with size control; (2) a relation runner that draws
relation parameters per case, applies the MG-707 transform (or MG-287's velocity scaling for `velocity_scale`),
computes the metric before and after and judges the case against the metric's MG-712 declaration; (3) an integrated
greedy shrinker (fixed pass order, fixpoint or 2,000 steps) and a counterexample writer (MGL through the MG-158
decompiler and formatter, SMF through the existing writer, a JSON record). Three CTest programs under
`tests/r6/metamorphic/harness/` prove it. Basis: Claessen & Hughes 2000, doi:10.1145/351240.351266 (QuickCheck:
generators and shrinking); MacIver et al. 2019, doi:10.21105/joss.01891 (Hypothesis: integrated shrinking,
reproducible failures).

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), CMake presets

**Primary Dependencies**: mg_core only (core score/random/sha256, midi SMF writer, mgl decompiler/formatter/parser/
compiler, analysis metric registry and MG-707 relations, MG-287 velocity scaling rule). No Qt, no network.

**Storage**: counterexample files written by the test (and by later studio commands) to a caller-given directory; the
library returns bytes and never touches the file system.

**Testing**: CTest `core.r6_property_harness`, `core.r6_property_shrink`, `core.r6_property_planted_bug` (programs in
`tests/core/CMakeLists.txt`, sources in `tests/r6/metamorphic/harness/`)

**Target Platform**: Windows x64 (Release; Qt-free core preset built by the gate)

**Project Type**: library module in mg_core (analysis)

**Performance Goals**: 1,000 cases of a family metric under one relation in under 60 s Release; shrink under 2,000 steps

**Constraints**: deterministic (case seed = splitmix64(seed XOR splitmix64(index))); no global random state, no clock;
offline; Qt-free

**Scale/Scope**: generated songs of 1-4 pitched tracks (+ optional drums on channel 10), 1-8 bars, 0-8 notes per bar
per track by default

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | C++20/MSVC/CMake only |
| II Offline deterministic core | PASS | seeded, no clock, no Qt/network include; bytes compared in tests |
| III Modular engines | PASS | analysis module using existing core/midi/mgl/analysis APIs |
| IV Verified MIDI correctness | PASS | counterexample SMF via the shipped writer; replay reads it back |
| V Test-first | PASS | three named tests written before the module |
| VI Honest quality | PASS | inapplicable/unknown/not-checkable counted; clean runs state the rule-of-three bound |
| VII Provenance/privacy | PASS | generated material only; planted bug only in the test; no paths in the JSON record |

Post-design re-check: PASS.

## Design

### Generator (`generateScore(caseSeed, GenSize)`)

ppq 480; metre 4/4 or 3/4 at bar 0, optional change at a later bar; tempo 60-180 qpm at tick 0, optional 1-2 changes
at bar starts; key: random tonic, major or minor; pitched tracks 1..maxTracks (channels 0.., first track role Lead,
others Bass/Pad/Piano), program 0; optional drum track (role Drums, channel 9, pitches 35-51); per track and bar 0..maxNotes
notes on a sixteenth grid with a 1-in-8 off-grid offset, duration 1/16..1 bar, pitch 36..96 (bass 28..55), velocity
30..120; one chord per bar (random root, major/minor triad, symbol set); sections (1-3, covering the bars) when
`sections`; ids assigned deterministically. `GenSize{maxTracks=3, maxBars=8, maxNotesPerBar=6, drums=true,
sections=true}`.

### Relations and parameters (`drawCase`)

Keys of MG-712. transpose: k in +/-1..11 (non-zero); tempo_scale: one of the six factors; time_shift:bars: +1..+3 bars;
time_shift:ticks: 1..beat-1 ticks; track_reorder: a seeded permutation; channel_remap: a seeded permutation of the 15
non-drum channels with 9 fixed; enharmonic_respell: identity on the score; section_reorder: inapplicable on a score
(reason `section_reorder.needs_mgl_document`); velocity_scale: MG-287 rule round(v x 0.82) clamped to 1..127.

### Judging

`invariant`: |after - before| <= tolerance; `equivariant` with map `x 1/f`: |after - before x den/num| <= 1e-5 x
max(1, |before|) (integer microsecond rounding); `known-change`/`undeclared`: not checkable; either value unknown:
unknown. Tolerance from the declaration unless the caller overrides it.

### Metrics under test

`MetricUnderTest{id, fn, decl}`; `registryMetric(id, relation)` builds `fn` from the metric's family compute
(baseline: `computeMetrics`; round-2 families: the existing per-family dispatch; audio: not supported, nullopt) and
`decl` from the card (MG-712). Tests may pass any function (the planted bug lives in the test only).

### Shrinker

Passes in order, each repeated until no step is accepted, the whole sequence repeated until a fixpoint or 2,000
tried steps: remove a track; remove a section (and its notes); remove a bar (notes starting in it, later events
shift back one bar); remove a note; halve a duration (min 1/16); simplify values (velocity -> 100, pitch -> nearer
60 by octaves, tempo -> 120, chords removed). A step is accepted when the relation (same parameters) is still applicable,
both values are known and the case still violates. Never removes the last note.

### Outputs

`RunReport` (JSON schema `midigenesis.r6.property_run.v1`): metric, relation, kind, map, tolerance, seed, cases,
applied, identity, inapplicable (by reason), unknown, not_checkable, passed, violations, first_violation, detectable
rate bound (3 / passed cases, `null` when a violation was found), counterexample record. Counterexample files: `<stem>.mgl`
(decompiled and formatted; the record states the decompiler warnings), `<stem>.mid`, `<stem>.json` (seed, case index,
case seed, relation, parameters, before, after, tolerance, notes, steps tried/accepted, end reason fixpoint|step_limit).

### Tests and evidence

- `core.r6_property_harness`: US3-1..3 (generator determinism, bounds), US1-2 (correct metric 1,000 cases, bound), US1-3
  (inapplicable counted), US1-4 (not checkable counted), equivariant tempo judging.
- `core.r6_property_shrink`: US2-1..3 (<= 4 notes, replay from saved SMF and from compiled MGL, step statistics, record fields).
- `core.r6_property_planted_bug`: US1-1 (found below index 200), US3-2 (byte-identical twice), committed sample equality.
- Evidence: `.autonomy/evidence/MG-711/` (count check, named-test logs: command, exit code, log sha256, revision).

## Project Structure

```text
include/midigenesis/analysis/metamorphic_harness.h
src/analysis/metamorphic_harness.cpp
tests/r6/metamorphic/harness/harness_check.cpp        # core.r6_property_harness
tests/r6/metamorphic/harness/shrink_check.cpp         # core.r6_property_shrink
tests/r6/metamorphic/harness/planted_bug_check.cpp    # core.r6_property_planted_bug
tests/r6/metamorphic/harness/counterexamples/         # committed planted-bug sample (mgl, mid, json)
tests/core/CMakeLists.txt
```

## Assumptions

- The relation catalogue (MG-707) and the declarations (MG-712) are used as merged; the harness adds no relation.
- section_reorder needs an MGL document; harness runs on generated scores count it inapplicable (a document mode is
  left to the studio command of R6-139).
- The planted-bug sample counterexample is committed; `core.r6_property_planted_bug` compares the regenerated files with
  it byte for byte.

## Known issues

- Analyze round 1 (0 CRITICAL/HIGH): E1 MEDIUM fixed (unknown-value case added to T004); E2 LOW the 60 s
  performance goal is observed in the test log, not asserted; C1 LOW core-release build in the lead gate (B6).
