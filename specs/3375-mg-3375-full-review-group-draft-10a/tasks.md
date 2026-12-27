# Tasks: Chord fit per note segment, by count and by duration (MG-3375)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/segments.md](contracts/segments.md)
**Tests**: requested by the spec (SC-001..SC-004).

CTest regex: `^(evaluation\.chord_fit_span|evaluation\.chord_fit_segments|cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted|backlog\.r8_359\.ac02|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$`
Planted faults: "onset only", "count equals time", "default changed"; each is a patch file in
MidiGenesis-tmp/spec-handover (planted-3375-*.patch) and makes a test in the regex fail. No switch in the code.
Goldens that change: tests/resources/generated/reference/cli/command-catalog.md, tests/resources/generated/mcp/tool-catalog.md
and the interop goldens with tests/fixtures/mcp/interop/tools.catalog.txt (new input property). Unchanged:
tests/fixtures/r6_adherence/*.json and every MIDI byte.

## Phase 1: Setup

- [X] T001 Read src/analysis/chord_fit_span.cpp, the chord_fit block of src/analysis/adherence/adherence_instrument.cpp (~518-555), src/cli/studio/studio_adherence.cpp (the `--baseline` pattern, ~78) and evaluate.adherence in src/mcp/tools/evaluation_tools.cpp (~745). (reader tick02, 2026-12-24: the named files exist; reading task, its result is T002-T007)

## Phase 2: Foundational

- [X] T002 In src/analysis/chord_fit_span.cpp factor the per-note cut loop into one walker; `spanChordFitByTrack` keeps its results exactly (existing `evaluation.chord_fit_span` cases unchanged). (reader tick02, 2026-12-24: src/analysis/chord_fit_span.cpp:53, :119; evaluation.chord_fit_span Passed)
- [X] T003 In include/midigenesis/analysis/chord_fit_span.h and the .cpp add `ChordFitSegment`, `TrackSegments`, `spanChordFitSegments(c, s)` and `addChordFitSegments(Json& report, const Composition& score)` and `chordFitSegmentsText(const Json& report)` (data-model: `track_index` "0-based place of the track in the song"; `ticks` "end - start > 0"; `chord` "null when none"; `chord_tone` "null when `chord` is null"; `span_chord_tone_count` "rounded to 6 places; null when no covered segment or no chord map"; order by track, note index, start). (reader tick02, 2026-12-24: include/midigenesis/analysis/chord_fit_span.h:38-62)

## Phase 3: User Story 1 - see each segment of a held note (P1)

**Independent test**: SC-001, SC-003, SC-004.

- [X] T004 [US1] Create tests/core_standalone/chord_fit_segments_check.cpp and register `evaluation.chord_fit_segments` in tests/adherence.cmake (links mg_studio_cli and mg_mcp, PASS_REGULAR_EXPRESSION "chord_fit_segments_check: OK", TIMEOUT 300): the held-E song saved as .mgproj, read with `studio adherence --plan --score --segments` with and without `--json` (segments, `track_index`, the text lines), without the flag (report equal to the flagged one without its new keys) and through MCP `evaluate.adherence` (`segments` true with `plan`; refused with `mcp.evaluate.brief` without it). (reader tick02, 2026-12-24: evaluation.chord_fit_segments Passed; tests/adherence.cmake:35-39)
- [X] T005 [US1] Cases `held_e`, `uncovered`, `sums`, `no_chords`, `rewritten` (the same chord as a new event: two segments) in tests/core_standalone/chord_fit_span_check.cpp (fixtures declare no tensions); planted fault "onset only". (reader PL, 2026-12-24: plant log spec-handover/MG-3375-plants-run-2026-12-24/planted-3375-onset-only.log: evaluation.chord_fit_span and chord_fit_segments fail; baseline-98beec08.log 5 of 5 passed)
- [X] T006 [US1] `--segments` in src/cli/studio/studio_adherence.cpp: call `addChordFitSegments` after the builder; input schema `segments` (boolean); output schema `chord_fit.segments`, `span_chord_tone_count`, `text`; `text` (the contract's lines) set only with the flag and printed by `printsText`. Case in tests/cli/studio/adherence/r6_studio_adherence.cmake (the `cli.r6_studio_adherence` script, which already compares the default output with the goldens in tests/fixtures/r6_adherence): one more run with `--segments` checks the keys; the existing golden comparisons catch planted fault "default changed". (reader tick02, 2026-12-24: src/cli/studio/studio_adherence.cpp:92-95, :138; tests/cli/studio/adherence/r6_studio_adherence.cmake:188-190; cli.r6_studio_adherence Passed)
- [X] T007 [US1] `segments` on evaluate.adherence in src/mcp/tools/evaluation_tools.cpp, keys under `instrument`, refusal `mcp.evaluate.brief` without `plan`; case in the `mcp.r6_evaluate_adherence` program. (reader tick02, 2026-12-24: src/mcp/tools/evaluation_tools.cpp:755-782; tests/core_standalone/r6_evaluate_adherence_check.cpp:77-80; mcp.r6_evaluate_adherence Passed)

## Phase 4: User Story 2 - count and duration side by side (P1)

**Independent test**: SC-002.

- [X] T008 [US2] Case `count_vs_time` in tests/core_standalone/chord_fit_span_check.cpp and through the command in tests/core_standalone/chord_fit_segments_check.cpp (C major over two bars, whole-bar F, eight eighth-note chord tones: time 0.5, count 0.888889); planted fault "count equals time". (reader PL, 2026-12-24: plant log spec-handover/MG-3375-plants-run-2026-12-24/planted-3375-count-equals-time.log: evaluation.chord_fit_span and chord_fit_segments fail; baseline-98beec08.log 5 of 5 passed)

## Phase 5: Polish

- [X] T009 Pages: `--segments` in docs/cli/README.md (the `adherence` row of the studio table) and `segments` in docs/mcp/README.md (`evaluate.adherence`). (reader tick02, 2026-12-24: docs/cli/README.md:4707, docs/mcp/README.md:935-940)
- [X] T010 Regenerate the goldens named above with cmake/goldens_update.cmake (classes mcp and the catalogs) and name them in the commit; confirm tests/fixtures/r6_adherence/*.json have no diff. (reader tick02, 2026-12-24: segments in tests/resources/generated/reference/cli/command-catalog.md and tests/resources/generated/mcp/tool-catalog.md; governance.r6_studio_catalog_docs, governance.r6_cli_parity, cli.r6_studio_adherence Passed)
- [X] T011 `ctest -N -R` with the regex (not empty), then the regex through the test token; record the three planted-fault lines. (reader PL, 2026-12-24: plant log spec-handover/MG-3375-plants-run-2026-12-24/planted-3375-onset-only.log, planted-3375-count-equals-time.log, planted-3375-default-changed-2026-12-24.log, all red; baseline-98beec08.log 5 of 5 passed)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 (T007 and T008 may swap; T004 and T005 are
written before T006 and T007 and fail until those are done). MVP: US1.
