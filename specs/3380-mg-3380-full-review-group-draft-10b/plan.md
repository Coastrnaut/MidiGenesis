# Implementation Plan: Non-chord tones are classified by position and resolution (MG-3380)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free classifier in mg_core analysis runs over MG-3375's segments and adds class, reason, resolution and flag to
each non-chord segment, plus per-track counts, under the same `--segments` flag of `studio adherence` and
`segments` of MCP `evaluate.adherence`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: MG-3375's `spanChordFitSegments` and `addChordFitSegments` (include/midigenesis/analysis/chord_fit_span.h);
the onset reading's strong-beat rule (metric_song.cpp, as documented in metric_registry.h `TrackChordFit`); Qt-free
**Storage**: none (read only)
**Testing**: CTest; new Qt-free program tests/core_standalone/non_chord_class_check.cpp registered in tests/adherence.cmake
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Constraints**: default output and MG-3375 fields unchanged; no metric registry row
**Scale/Scope**: about 3 h (split named below)

## Constitution Check

- mg_core Qt-free: pass. Metrics as guards, not quality: classes are descriptive, flags advisory. Pass.
- Golden hashes: adherence fixtures unchanged (flag-gated); the command catalog golden changes (it prints the output
  schema) and is regenerated. MIDI untouched.

## Design

| Piece | File | Change |
|------|------|--------|
| Classifier | src/analysis/non_chord_class.cpp, include/midigenesis/analysis/non_chord_class.h | `std::vector<std::optional<NonChordPart>> classifyNonChordParts(const Composition&, const TrackSegments&, const HarmonicSettings&)`, one entry per segment, rules in spec FR-002 order; previous and next note (Clarifications Q1), a step is 1-2 semitones; the chord rules of MG-2039 (declared in src/analysis/chord_fit_rules.h) and the onset reading's strong-beat rule (`detail::onStrongBeat` in src/analysis/metric_families.h) are shared, not copied |
| Output | `addChordFitSegments` (MG-3375) | for each segment with `chord_tone` false: `class`, `reason`, `resolves_to`, `flag`; per track `non_chord`, `flagged`; text line ", flagged F" |
| CMake | none | src/CMakeLists.txt globs src/analysis; a new configure is needed |
| Pages | docs/cli/README.md (`studio adherence`), docs/mcp/README.md (`evaluate.adherence`) | the classes and their limit in chord tracks |
| Golden | tests/resources/generated/reference/cli/command-catalog.md | regenerated (output schema) |

Reasons (fixed text): suspension "held from the previous chord, where it was a chord tone, and resolves by step down"
(or "up"); passing "approached and left by step in one direction between chord tones" (prefix "accented, " when
strong); neighbour "steps away and back to the same chord tone" (prefix likewise); appoggiatura "approached by leap on
a strong beat and resolved by step the other way"; unexplained "not a chord tone and not approached or left as a
passing, neighbour, suspended or leaning note".

## Tests

`evaluation.non_chord_class` (tests/core_standalone/non_chord_class_check.cpp): cases `suspension` (fixture A),
`unexplained` (fixture B), `walking` and `root_fifth` (US2), `accented` (a passing tone on beat 3), `neighbour`
(E F E over C), `appoggiatura` (C major: G, leap up to D on beat 3, step down to C), `unresolved` (fixture A with the B
replaced by a leap to G: unexplained), `edges` (no next note; uncovered segments and chord tones have no `class`
key; an overlapping next note does not resolve), `rewritten` (a passing tone held over the same chord written again is passing
in both parts). `evaluation.chord_fit_segments` reads fixtures A and B and the walking bass the person's way, through
`studio adherence --segments`. The `cli.r6_studio_adherence` goldens keep the default output.

CTest regex: `^(evaluation\.non_chord_class|evaluation\.chord_fit_span|evaluation\.chord_fit_segments|cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`

Planted faults (patch files in MidiGenesis-tmp/spec-handover): "every non-chord tone flagged" (walking bass flagged 4), "onset only" (fixture A's G segment not found,
so no suspension), "suspension without resolution" (the `unresolved` case comes out advisory).

## Complexity Tracking

About 3 h. Split if over: the appoggiatura class and the `accented` prefix move to a follow-up id. The studio window
view is a split for the studio window slot.
