# Tasks: Whole-song MIDI to MGChart importer (MG-3714)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: requested by the spec (SC-001..SC-006).

## Phase 1: Setup

- [x] T001 Create include/midigenesis/mgl/chart_import.h (ImportOptions with dialect funk default and maxChartBytes 16 MiB, ImportResult, importMidi) and an empty src/mgl/chart_import.cpp

## Phase 2: Foundational (format extension, blocks all stories)

- [x] T002 Add LaneMidi (channel 0..15, optional program) map to ChartDocument and optional program to BuiltLane in include/midigenesis/mgl/chart.h
- [x] T003 Read the CHART 3 `LANE <code> channel=<1..16> [program=<0..127>]` header line before the first PAT or SECTION, with refusals for unknown lane, duplicate, ranges, unknown option and missing channel, in src/mgl/chart_reader.cpp
- [x] T004 Apply LANE channel and program to built lanes in src/mgl/chart_expand.cpp
- [x] T023 PPQ and MAP header lines (reader), exact map and PPQ in the expander, SMF division and end, zero-length note-off ordering, in src/mgl/chart_reader.cpp, src/mgl/chart_expand.cpp, src/mgl/chart_smf.cpp
- [x] T005 Write one program change at tick 0 after the track name for lanes with a program, and set Track channel and program in toComposition, in src/mgl/chart_smf.cpp
- [x] T022 LANE line tests (accepted line sets channel and program change; each refusal; CHART 2 refuses; a chart without LANE exports unchanged bytes) in tests/mgl/chart_import_check.cpp
- [x] T006 Document the LANE, PPQ and MAP lines and zero-length TAKE notes in docs/mgl/chart.md (prose section; keep core.chart_reference green)

## Phase 3: User Story 1 - Import a whole song (P1) MVP

**Independent test**: core.chart_import round-trip fixtures.

- [x] T007 [US1] Read the SMF, pair notes first in, first out per track, channel and pitch, build parts (channel, drum, program at first note), scale ticks by 480/PPQ in src/mgl/chart_import.cpp
- [x] T008 [US1] Lay out bars from time signatures, place tempo and metre events on bar starts, choose exact BPM text, cut sections (200 bars, 4096 notes per lane, no note crossing), assign lanes (overlaps to further lanes) and write CHART 3 text in src/mgl/chart_import.cpp
- [x] T009 [US1] Self-check: compile the chart, re-read the SMF, compare parts, tempo map and metres at source PPQ in src/mgl/chart_import.cpp
- [x] T010 [US1] Report JSON mg.chart.import/1 in src/mgl/chart_import.cpp
- [x] T011 [US1] CLI `chart-import` and the 16 MiB midi-export chart limit in src/cli/main.cpp (option table, usage, dispatch)
- [x] T012 [US1] Fixture test tests/mgl/chart_import_check.cpp registered as core.chart_import in tests/mgl/CMakeLists.txt: format 0 and 1, PPQ 96/383/480/960, odd ticks, mid-bar tempo and metre changes, zero-length notes, drums, overlapping same-pitch notes, 16 programs, byte-identical reruns, 10,000-note timing
- [x] T013 [US1] CLI test tests/cli/chart_import.cmake registered as cli.chart_import: import, midi-export, refusal writes nothing

## Phase 4: User Story 2 - Refusals (P1)

- [x] T014 [US2] All refusal codes of contracts/cli.md with track and tick in src/mgl/chart_import.cpp
- [x] T015 [US2] One planted fixture per refusal code in tests/mgl/chart_import_check.cpp

## Phase 5: User Story 3 - Reported losses (P2)

- [x] T016 [US3] Count every report-only code of contracts/cli.md in src/mgl/chart_import.cpp
- [x] T017 [US3] Fixture with controllers, bend, aftertouch, lyric, sysex, later program change, key signature in tests/mgl/chart_import_check.cpp

## Phase 6: User Story 4 - MCP tool (P3)

- [x] T018 [US4] MCP tool chart.import_midi in src/mcp/tools/mgl_tools.cpp and parity row in src/mcp/cli_parity.cpp
- [x] T019 [US4] Regenerate MCP catalogue, census, interop catalogue, interface index and studio audit goldens; docs/mcp/README.md

## Phase 7: Polish

- [x] T020 docs/cli/README.md entry for chart-import
- [x] T024 Dev check (not committed): 200 Lakh files from folds 1-4 (never fold 0) of MidiGenesis-tmp/lakh-run/select/corpus.tsv; refusal counts per code only
- [x] T021 Build, targeted tests (feature, touched areas, agent-ninja-product), quickstart results

## Dependencies

T001 → T002..T005 → T007..T011 → T012..T013; US2/US3 extend the same file after US1; US4 after US1.
Parallel: T006 with T007; T020 with T018.

## Phase 8: Convergence

- [x] T025 Add an MCP handler test for chart.import_midi (same chart, chart_sha256 and report as importMidi on a planted fixture; chart.import.base64, chart.import.dialect and chart.import.too_large refusals) in tests/mgl/chart_import_check.cpp per SC-005 (missing)
- [x] T026 Leave the generated-staleness goldens (interface-index.json, studio-action-audit.json/.md) to the lead's regeneration on main per cmake/regen_generated.cmake, and note it in the quickstart results per T019 (partial)
