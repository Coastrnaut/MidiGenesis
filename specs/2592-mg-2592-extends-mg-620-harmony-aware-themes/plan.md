# Implementation Plan: Chord-beat fit, section scale fit and harmony-relative themes (MG-2592)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Part A (chord-fit details, US1/US2): a Qt-free `chordBeatAndSectionScaleFit(const Composition&, const HarmonicSettings&)`
in src/analysis/chord_beat_fit.cpp (new; header include/midigenesis/analysis/chord_beat_fit.h) computing the chord-beat
share per track and per-section in-scale shares with the key of `sectionCadencesLocalKey`
(include/midigenesis/analysis/section_cadence.h). `adherenceInstrumentJson` (src/analysis/adherence/adherence_instrument.cpp:367,
chord_fit block ~519-556) adds `chord_beat_chord_tones`/`chord_beat_reason` to each track row and a `sections` array. The
existing `TrackChordFit` / `melodyChordFitByTrack` (include/midigenesis/analysis/metric_registry.h:333-343) are not changed,
because they feed registry song metrics.

Part B (RELATIVE mode, US3): add `FollowMode::Relative` (include/midigenesis/mgl/ast.h:197) and realise it in
`followHarmony` (src/mgl/theme_follow.cpp:95; contract comment in include/midigenesis/mgl/theme_follow.h). Carry the word
through the parser (src/mgl/parser.cpp ~1419: "SNAP or TRANSPOSE" -> add RELATIVE), JSON (src/mgl/ast_json.cpp:637, 982),
formatter (src/mgl/format.cpp:271), the directives rule text (src/mgl/directives.cpp:780-812), the MGL guide text
(src/mgl/examples.cpp:244), the grammar (docs/mgl/grammar/mgl-1.ebnf:438 `follow_mode`, docs/mgl/grammar/mgl-1.grammar.json:1303)
and the schema enum (docs/mgl/mgl-1.schema.json:58). The compiler call (src/mgl/compiler.cpp:988) and lint call
(src/mgl/lint.cpp:548) pass the mode through unchanged.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (analysis, mgl, theory) | **Storage**: plan text and its
JSON form only | **Testing**: tests/core_standalone/mg2592_harmony_relative_check.cpp (new) registered in tests/core/CMakeLists.txt
beside `core.mgl_theme_follow` as `backlog.r8_319.ac01..ac04`; existing `core.mgl_theme_follow`, `^mgl\.`, `cli.r6_studio_adherence`
| **Target Platform**: Windows of record, Linux, macOS | **Project Type**: desktop + CLI | **Performance Goals**: one extra
pass over notes per track | **Constraints**: plans without RELATIVE compile byte-identically; registry metrics unchanged |
**Scale/Scope**: about 4 h (split)

## Constitution Check

Qt-free core PASS; deterministic, offline PASS; MGL versioning: an additive mode word (minor grammar addition, recorded in
docs/mgl/grammar/versioning.md) PASS; no registry row, no metric value, no CHART input change PASS.

## Design notes

- RELATIVE reading: reference chord = tonic triad of the plan's start key plus its diatonic seventh. Each theme note is a
  role (pitch class = root, third, fifth or seventh of the reference, with its octave relative to the reference root) or a
  step: k key-scale steps (or, if out of scale, s semitones) above the preceding role note (the first note before any role
  is measured from the reference root).
- Realisation per note against the chord sounding at its start: role -> that chord's role pitch class (seventh of a triad
  -> root + 12), nearest to role octave; step -> preceding realised role pitch + k key-scale steps (or + s semitones);
  over no chord -> unchanged; fold 0..127.
- Chord-beat change ticks: start of every chord event after the first whose root or pitch-class set differs from the
  previous event's.
- Section rows: sections from `sectionCadencesLocalKey(c)` (firstBar..lastBar, key, keySource); per track the in-scale
  share of note duration inside the section in that key's scale.

## Project Structure

```text
include/midigenesis/analysis/chord_beat_fit.h (new), src/analysis/chord_beat_fit.cpp (new)
src/analysis/adherence/adherence_instrument.cpp, src/cli/studio/studio_adherence.cpp (schema text)
include/midigenesis/mgl/ast.h, include/midigenesis/mgl/theme_follow.h, src/mgl/theme_follow.cpp, src/mgl/parser.cpp,
src/mgl/ast_json.cpp, src/mgl/format.cpp, src/mgl/directives.cpp, src/mgl/examples.cpp
docs/mgl/grammar/mgl-1.ebnf, docs/mgl/grammar/mgl-1.grammar.json, docs/mgl/mgl-1.schema.json, docs/mgl/grammar/versioning.md
tests/core_standalone/mg2592_harmony_relative_check.cpp (new), tests/core/CMakeLists.txt
```

## Splits (proposed)

MG-2592a = Part A (AC-1, AC-3; about 1.5 h). MG-2592b = Part B (AC-2, AC-4; about 2.5 h). Disjoint files except the shared
test file, which can be two files if split.

## Complexity Tracking

None.
