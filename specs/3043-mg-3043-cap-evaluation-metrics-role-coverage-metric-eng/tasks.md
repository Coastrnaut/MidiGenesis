# Tasks: MG-3043 A stray note is not counted as a part that plays

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/coverage-report.md](contracts/coverage-report.md)

**Tests**: requested (FR-004, SC-001..SC-003).

**CTest regex** (feature and touched areas):
`^(analysis\.coverage_report_(states|planted)|cli\.analyze_coverage|cli\.analyze(_all_metrics|_melody_source)?|cli\.r6_seam_metrics_in_analyze|cli\.open_notes|mgl\.genre\.kept_and_checked|core\.metrics_identity_w1|governance\.r6_test_honesty)$`

**Planted fault** (`analysis.coverage_report_planted` must reject it):
- PF-1: the real report of US1 scenario 1 with the lead's `state` set to "playing", `playing_parts` set to 4 and `full` set to true (one stray note counted as full coverage).

## Phase 1: Setup

- [x] T001 (read while building; group-logs/g15/build-2.log) Read src/core/score.cpp:35-45 (`totalBars`), include/midigenesis/core/time.h:76-90 (`tickToBar`, `barToTick`), include/midigenesis/analysis/playing_report.h, src/cli/main.cpp:1040-1050 and tests/analysis/playing_report_check.cpp

## Phase 2: Foundational

- [x] T002 (build-2.log rc 0) Create include/midigenesis/analysis/coverage_report.h (MG-3043 comment, contract path, Qt-free, "not the song-wide instrumentation coverage; read by no CHART, range, score or gate"): `PartCoverage{part, role, notes, barsSounded, state}`, `RoleCoverage{role, parts, state}`, `CoverageReport{songBars, parts, playingParts, partCount, full, roles; bool empty() const}`, `CoverageReport coverageReport(const Composition&)`, `Json coverageReportToJson(const CoverageReport&)`

## Phase 3: User Story 1 - A stray note shows as stray (P1)

**Goal**: playing / stray / silent per part, full flag, role line. **Independent Test**: `analysis.coverage_report_states`.

- [x] T003 (test-a1.log: analysis.coverage_report_states passed) [US1] Create src/analysis/coverage_report.cpp: `songBars = c.totalBars()`; per track in score order, `barsSounded` = bars b in 0..songBars-1 with a note of duration > 0 where "start < barToTick(b + 1) and start + duration > barToTick(b)" (data-model.md); state "silent: notes == 0. playing: barsSounded >= 2, or songBars == 1 and barsSounded == 1. stray: otherwise" (data-model.md); `playingParts`, `partCount`, `full = playingParts == partCount`; roles in TrackRole order with "state = best of playing > stray > silent"
- [x] T004 (test-a4.log: cli.analyze_coverage passed, schema checked) [US1] Write `coverageReportToJson` per contracts/coverage-report.md (schema "mg.coverage_report/1", about text, song_bars, parts, playing_parts, parts_total, full, roles)
- [x] T005 (test-a1.log: analysis.coverage_report_states passed) [P] [US1] Create tests/analysis/coverage_report_check.cpp case `states`: 16-bar 4/4 song with Drums, Bass, Keys playing every bar and Lead with one quarter note in bar 9 -> Lead stray (1 of 16), 3 of 4, full false; Lead playing bars 9-16 -> playing (8), full true; an empty Lead -> silent, full false; Pad one note from bar 1 to the end of bar 8 -> playing (8); plus a one-bar song (one note -> playing), a note crossing one bar line (2 bars -> playing), a part of only length-zero notes -> stray with 0 bars, and notes past the last section's end not counted
- [x] T006 (test-a1.log; the mg_core_tests runner is covered by the existing test-runners honesty entry, the new cmake script by g15-analyze-reports) Register `analysis.coverage_report_states` and `analysis.coverage_report_planted` in tests/analysis/CMakeLists.txt (pattern lines 3-10, PASS "coverage_report_check <case>: OK", TIMEOUT 300); add the reviewed entry to tests/r6/end_user_paths/honesty-reasons.json

## Phase 4: Polish

- [x] T007 (test-a1.log: analysis.coverage_report_planted passed) Add case `planted`: a checker of the JSON against the rule recomputed from the song (per part bars and state, playing count, full) passes on the real report of US1 scenario 1 and rejects PF-1; print "coverage_report_check planted: OK" only then
- [x] T008 (test-a4.log: cli.analyze_coverage passed) In src/cli/main.cpp include coverage_report.h and after line 1047 add `if (const auto cov = analysis::coverageReport(c.value()); !all && !cov.empty()) out["coverage"] = analysis::coverageReportToJson(cov);  // MG-3043`
- [x] T009 (test-a4.log: cli.analyze_coverage passed; built as tests/cli/analyze_reports_g15.cmake with REPORT=coverage on a planted plan, the --all check included) Create tests/cli/analyze_coverage.cmake and register `cli.analyze_coverage` in tests/cli/CMakeLists.txt (fixture cli_song): parse each output with `string(JSON ...)`: `analyze ref.mgproj` has a top-level `coverage` object with schema mg.coverage_report/1; `analyze ref.mgproj --all` has no top-level `coverage` key
- [x] T010 (MidiGenesis-tmp/group-logs/g15/test-final-product.log, 2026-12-24, test token 1/3: all 11 tests of the regex passed inside the wider product run; the 10 failures of that run are other tests) Run the CTest regex above through the build and test tokens; all pass (SC-003: `cli.analyze_all_metrics` unchanged)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007; T008 after T004; T009 after T008; T010 last.

## Implementation Strategy

About 1.5 hours, no split (the studio display is MG-3043-gui). MVP = T002-T006, T008.
