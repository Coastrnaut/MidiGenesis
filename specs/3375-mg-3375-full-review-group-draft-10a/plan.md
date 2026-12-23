# Implementation Plan: Chord fit per note segment, by count and by duration (MG-3375)

**Branch**: `feat/spec-ahead-9` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Expose the segments MG-2039 already walks, and a count share beside its duration share, behind an opt-in
`--segments` on `studio adherence` and `segments` on MCP `evaluate.adherence`, following the MG-2632 `--baseline`
pattern (added after the builder; nothing changes without the flag).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core analysis (include/midigenesis/analysis/chord_fit_span.h, src/analysis/chord_fit_span.cpp);
studio CLI src/cli/studio/studio_adherence.cpp; MCP src/mcp/tools/evaluation_tools.cpp; Qt-free
**Storage**: none (read only)
**Testing**: CTest; extend tests/core_standalone/chord_fit_span_check.cpp (test `evaluation.chord_fit_span`) and add a
run to the `cli.r6_studio_adherence` script
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Constraints**: default outputs byte-identical; onset values and the E29 0.5 line unchanged; no metric registry row
**Scale/Scope**: about 2 h

## Constitution Check

- mg_core Qt-free: the new function lives in mg_core analysis with no Qt. Pass.
- Golden hashes: the adherence fixtures (tests/fixtures/r6_adherence/*.json) do not change; the command catalog golden
  changes (new option). MIDI untouched.
- Metrics never treated as quality judgements: descriptive, no pass line. Pass.

## Design

| Piece | File | Change |
|------|------|--------|
| Segment walk | src/analysis/chord_fit_span.cpp | factor the per-note cut loop into one walker used by `spanChordFitByTrack` (unchanged results) and a new `spanChordFitSegments(c, s)` returning per track the segments {note, pitch, start, end, chord index, chordTone} and `countShare` |
| Declaration | include/midigenesis/analysis/chord_fit_span.h | `struct ChordFitSegment`, `struct TrackSegments`; `std::vector<TrackSegments> spanChordFitSegments(const Composition&, const HarmonicSettings&)`; `void addChordFitSegments(Json& report, const Composition& score)` (fills `chord_fit.segments` and each track's `span_chord_tone_count`; tracks matched by order, as the instrument does); `std::string chordFitSegmentsText(const Json& report, const Composition& score)` |
| CLI | src/cli/studio/studio_adherence.cpp | after the builder: `if (inv.params["segments"].asBool()) analysis::addChordFitSegments(j, score)`; schema `segments` (boolean); output schema `chord_fit.segments`, `span_chord_tone_count`, `text`; `printsText` with `text` only when the flag is given |
| MCP | src/mcp/tools/evaluation_tools.cpp (~745) | same on `r["instrument"]` when `a["segments"]` is true, refused without `plan`; input schema `segments` |
| Pages | docs/cli/README.md (`studio adherence`), docs/mcp/README.md (`evaluate.adherence`) | what `--segments` shows |
| Goldens | tests/resources/generated/reference/cli/command-catalog.md, tests/resources/generated/mcp/tool-catalog.md, tests/fixtures/mcp/interop (schema hash) | regenerated with cmake/goldens_update.cmake |

Chord symbol: the chord event's `symbol` field (include/midigenesis/core/score.h `ChordEvent`), as stored; an empty
symbol is printed as "" (no name is invented).

## Tests

- `evaluation.chord_fit_span` (extend chord_fit_span_check.cpp): cases `held_e` (C bar, G bar, E held over both: two
  segments, C true, G false, one bar each), `count_vs_time` (one whole-bar non-chord tone, eight eighth-note chord
  tones: time 0.5, count 8/9), `uncovered` (a note past the chord map: one segment with chord null), `sums` (segment
  ticks equal `spanChordFitByTrack` totals on every fixture of the file), `no_chords` (empty segments, count null).
- `cli.r6_studio_adherence` (CMake script tests/cli/studio/adherence/r6_studio_adherence.cmake, goldens in
  tests/fixtures/r6_adherence): one more run with `--segments` checks the keys; its existing golden comparisons keep
  the default output byte-identical.
- `mcp.r6_evaluate_adherence`: `segments: true` adds the keys; default unchanged; refused without `plan`.
- `evaluation.chord_fit_segments` (new, tests/core_standalone/chord_fit_segments_check.cpp, links mg_studio_cli and mg_mcp):
  the person's way. The held-E and count songs are saved as .mgproj and read with `studio adherence --segments`, with and
  without `--json`, and through MCP `evaluate.adherence`.

CTest regex: `^(evaluation\.chord_fit_span|evaluation\.chord_fit_segments|cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted|backlog\.r8_359\.ac02|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`

Planted faults (patch files in MidiGenesis-tmp/spec-handover, never a switch in the code): "onset only" (segments judged by
the onset chord: the held-E G segment comes out true), "count equals time" (count share computed from ticks: 0.5 instead of
8/9), "default changed" (segments added without the flag: the fixture byte check fails).

## Complexity Tracking

About 2 h. The studio window's segment view is a split for the studio window slot.
