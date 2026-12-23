# Tasks: Chord fit per note segment, by count and by duration (MG-3375)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/segments.md](contracts/segments.md)
**Tests**: requested by the spec (SC-001..SC-004).

CTest regex: `^(evaluation\.chord_fit_span|cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted|backlog\.r8_359\.ac02|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`
Planted faults: "onset only", "count equals time", "default changed"; each makes a test in the regex fail.
Golden that changes: tests/resources/generated/reference/cli/command-catalog.md. Unchanged: tests/fixtures/r6_adherence/*.json
and every MIDI byte.

## Phase 1: Setup

- [ ] T001 Read src/analysis/chord_fit_span.cpp, the chord_fit block of src/analysis/adherence/adherence_instrument.cpp (~518-555), src/cli/studio/studio_adherence.cpp (the `--baseline` pattern, ~78) and evaluate.adherence in src/mcp/tools/evaluation_tools.cpp (~745).

## Phase 2: Foundational

- [ ] T002 In src/analysis/chord_fit_span.cpp factor the per-note cut loop into one walker; `spanChordFitByTrack` keeps its results exactly (existing `evaluation.chord_fit_span` cases unchanged).
- [ ] T003 In include/midigenesis/analysis/chord_fit_span.h and the .cpp add `ChordFitSegment`, `TrackSegments`, `spanChordFitSegments(c, s)` and `addChordFitSegments(Json& report, const Composition& score)` (data-model: `ticks` "end - start > 0"; `chord` "null when none"; `chord_tone` "null when `chord` is null"; `span_chord_tone_count` "rounded to 6 places; null when no covered segment or no chord map"; order by track, note index, start).

## Phase 3: User Story 1 - see each segment of a held note (P1)

**Independent test**: SC-001, SC-003, SC-004.

- [ ] T004 [US1] Cases `held_e`, `uncovered`, `sums`, `no_chords` in tests/core_standalone/chord_fit_span_check.cpp (fixtures declare no tensions); planted fault "onset only".
- [ ] T005 [US1] `--segments` in src/cli/studio/studio_adherence.cpp: call `addChordFitSegments` after the builder; input schema `segments` (boolean); output schema `chord_fit.segments`, `span_chord_tone_count`; text line "TRACK: segments N, chord tones by count X, by time Y". Case in tests/cli/studio/adherence/r6_studio_adherence.cmake (the `cli.r6_studio_adherence` script, which already compares the default output with the goldens in tests/fixtures/r6_adherence): one more run with `--segments` checks the keys; the existing golden comparisons catch planted fault "default changed".
- [ ] T006 [US1] `segments` on evaluate.adherence in src/mcp/tools/evaluation_tools.cpp, keys under `instrument`; case in the `mcp.r6_evaluate_adherence` program.

## Phase 4: User Story 2 - count and duration side by side (P1)

**Independent test**: SC-002.

- [ ] T007 [US2] Case `count_vs_time` in chord_fit_span_check.cpp (C major over two bars, whole-bar F, eight eighth-note chord tones: time 0.5, count 0.888889); planted fault "count equals time".

## Phase 5: Polish

- [ ] T008 Regenerate tests/resources/generated/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs <path> --write`) and name it in the commit; confirm tests/fixtures/r6_adherence/*.json have no diff.
- [ ] T009 `ctest -N -R` with the regex (not empty), then the regex through the test token; record the three planted-fault lines.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 (T006 and T007 may swap).
