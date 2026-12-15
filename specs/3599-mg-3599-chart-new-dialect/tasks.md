# Tasks: declared chords in a new MG Chart dialect version (MG-3599, design v2 F4)

**Input**: spec.md, plan.md. Nothing is built yet: every task is open until the lead schedules MG-3599 on a main that
contains F2 and F3. A task is ticked only when its code is on main and, for a check, the named test passed in a recorded
gate run.

## Phase 1: Baseline

- [x] T001 Record the baseline before any edit: the regression tests of plan.md pass on the starting main, and the four
  corpus tables (f1, f5, f6, f8 in C:/GIT/MidiGenesis-tmp) are rerun and saved with SHA256SUMS as the comparison point.
  Done at origin/main 429b2dd6b (its regression tests passed in gate 8b, MG-1000 run 20261215T121058Z): development run
  C:/GIT/MidiGenesis-tmp/f4-baseline (f1, f5, f6, f8, README.txt, SHA256SUMS)

## Phase 2: Reader and score (User Story 1, FR-001..006)

- [x] T002 Reader document: version and per-section declared chords in include/midigenesis/mgl/chart.h (plan seam
  "Reader document")
- [x] T003 Reader: `CHART 2` head line and `CHORDS` section lines, version 2 only (seams "Reader head words", "Reader
  section lines"); the five new codes in src/mgl/chart_codes.cpp
- [x] T004 Score: declared chords into `Composition::chords` for version 2 in `toComposition`; `mgchart.version` in the
  chart project metadata for version 2 only
- [x] T005 Test `core.chart_chords` (new tests/mgl/chart_chords_check.cpp, case `reader`): story 1 scenarios 1-4,
  SC-002 (version-2 copies of both fixtures give the recorded MIDI hash), SC-004 (5 planted errors per dialect)

## Phase 3: Chord fit (User Story 2, FR-007..008)

- [x] T006 F1 check: `chart.check.chord_fit` notes and the version-2 summary fields in src/mgl/chart_check.cpp
- [x] T007 Test `core.chart_chords` case `fit` and `mcp.chart_check` unchanged for version 1: story 2 scenarios 1-3,
  SC-003 (10 strong-beat notes, 7 chord tones, 3 located misses, still accepted)

## Phase 4: The other chart tools (User Story 4, FR-009..013)

- [x] T008 F6: declared chord source in src/analysis/chart_analysis.cpp (version-2 field only)
- [x] T009 F5: format rules skip version and `CHORDS` lines; the equality proof compares chord lists
- [x] T010 F8: chord comparison, `chart.refresh.chords` refusal and version-2 canonical export in
  src/workspace/chart_refresh.cpp
- [x] T011 F3: `CHART` as a song-header line in `blocksOf`; chord effects scoped by the patch time range
- [x] T012 Test `core.chart_chords` case `tools`: story 4 scenarios 1-4 and F2 (chord-fit notes never sent), SC-006
  (5 of 5)

## Phase 5: Frozen version 1 (User Story 3, FR-002, FR-014..016)

- [x] T013 Run the 22 regression tests of plan.md with no expected file edited (SC-001), plus the Qt-free guards and the
  catalog, census and coverage checks touched by any schema text change. Done at d4f9873a2: the chart_, interop, catalog,
  cli_reference and toolsafety tests 78/78 and agent-ninja-product 2193/2193, no expected file of the regression set
  edited (only the generated catalogs for the two output schemas)
- [x] T014 Rerun the four corpus tables as development runs and compare them with T001 apart from timing columns
  (SC-005); README and SHA256SUMS beside the output. Done: C:/GIT/MidiGenesis-tmp/f4-after against f4-baseline - F1 tables
  byte-identical, F5/F6/F8 identical apart from the ms columns and slowest-song lines
- [x] T015 Register `core.chart_chords` (cases reader, fit, tools) in tests/mgl/CMakeLists.txt with a pass line per case: tests
  core.chart_chords_reader, core.chart_chords_fit, core.chart_chords_tools

## Dependencies

- T001 first. T002 → T003 → T004 → T005. T006 needs T004; T007 needs T006. T008-T011 need T004 and can run in any order
  (disjoint files); T012 needs them. T013-T015 last.
- Start only after F2 and F3 (MG-3596, MG-3597) are on main.
