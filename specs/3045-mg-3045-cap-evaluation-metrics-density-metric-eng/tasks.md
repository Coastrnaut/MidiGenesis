# Tasks: MG-3045 Density shows both how many notes and how long they sound

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/density-report.md](contracts/density-report.md)

**Tests**: requested (FR-005, SC-001..SC-003).

**CTest regex** (feature and touched areas):
`^(analysis\.density_report_(parts|sections|planted)|cli\.analyze_density|cli\.analyze(_all_metrics|_melody_source)?|cli\.r6_seam_metrics_in_analyze|cli\.open_notes|mgl\.genre\.kept_and_checked|analysis\.playing_(report|articulation)|core\.metrics_identity_w1|governance\.r6_test_honesty)$`

**Planted faults** (`analysis.density_report_planted` must reject both):
- PF-1: the real report of US1 scenario 2 with `sounding_beats` and `sounding_share` removed from the hi-hat's part entry (count only).
- PF-2: the same report with `notes` and `notes_per_bar` removed from the first section's entry (time only).

## Phase 1: Setup

- [x] T001 (read while building; group-logs/g15/build-2.log) Read include/midigenesis/analysis/playing_report.h, src/analysis/playing_report.cpp:20-62,158-170, src/core/score.cpp:35-45, include/midigenesis/core/time.h:63-90, src/cli/main.cpp:1040-1050 and tests/analysis/CMakeLists.txt:1-10

## Phase 2: Foundational

- [x] T002 (build-2.log rc 0) Create include/midigenesis/analysis/density_report.h (MG-3045 comment, contract path, Qt-free, no I/O, "not one of the song's density metrics; read by no CHART, range, score or gate"): `PartDensity{part, role, notes, notesPerBar, soundingBeats, soundingShare}`, `SectionDensity{section, startBar, bars, notes, notesPerBar, soundingBeats, soundingShare}`, `DensityReport{songBars, songBeats, parts, sections; bool empty() const}`, `DensityReport densityReport(const Composition&)`, `Json densityReportToJson(const DensityReport&)`

## Phase 3: User Story 1 - A few long notes and many short ones are told apart (P1)

**Goal**: four values per part and per section. **Independent Test**: `analysis.density_report_parts` and `analysis.density_report_sections`.

- [x] T003 (test-a1.log: analysis.density_report_parts passed) [US1] Create src/analysis/density_report.cpp per data-model.md: `songBars = c.totalBars()`, `songEnd = barToTick(songBars)`, beats = ticks / `timeMap.ppq()`; per part "notes = notes with start < songEnd (length 0 included)", time = merged spans of notes of length > 0 cut to [0, songEnd); per section range [barToTick(startBar), barToTick(startBar + bars)) cut at songEnd, notes starting in it over all parts, time = merged spans of all parts cut to it; divisions give 0 when the divisor is 0; `empty()` when the song has no tracks
- [x] T004 (test-a4.log: cli.analyze_density passed, schema checked) [US1] `densityReportToJson`: keys of contracts/density-report.md (`schema` "mg.density_report/1", `about`, `song_bars`, `song_beats`, `parts`, `sections`), every double rounded to 4 decimals
- [x] T005 (test-a1.log: analysis.density_report_parts passed) [P] [US1] Create tests/analysis/density_report_check.cpp, case `parts`: US1 scenarios 1, 3 and 4 (pad 2 notes 0.25/bar 32 beats 1.0; hats 64 notes 8/bar 16 beats 0.5; a 3-note chord for one bar 3 notes 4 beats; an empty part 0, 0, 0, 0) and the edge cases (a zero-length note adds a count and no time; a note past the end is cut; a note starting at the end is not counted), compared within 0.0001
- [x] T006 (test-a1.log: analysis.density_report_sections passed) [US1] Case `sections`: US1 scenario 2 (two 4-bar sections, 33 notes, 8.25/bar, 16 beats, share 1.0 each); a note crossing the boundary counts in its first section and sounds in both; a song without sections has an empty list; a 6/8 bar counts 3 quarter-note beats
- [x] T007 (test-a1.log: analysis.density_report_planted passed) [US1] Case `planted`: a checker that recomputes every value from the song and requires all four values in every part and section entry passes on the real report of scenario 2 and rejects PF-1 and PF-2; print "density_report_check planted: OK" only when both are rejected
- [x] T008 (test-a1.log, three tests registered) [US1] Register `analysis.density_report_parts`, `analysis.density_report_sections` and `analysis.density_report_planted` in tests/analysis/CMakeLists.txt (pattern lines 3-10, PASS "density_report_check <case>: OK", TIMEOUT 300); add the reviewed entry to tests/r6/end_user_paths/honesty-reasons.json
- [x] T009 (test-a4.log: cli.analyze_density passed) [US1] In src/cli/main.cpp include density_report.h and after the `playing` line (~1047) add `if (const auto density = analysis::densityReport(c.value()); !all && !density.empty()) out["density"] = analysis::densityReportToJson(density);  // MG-3045`
- [x] T010 (test-a4.log: cli.analyze_density passed; built as the shared tests/cli/analyze_reports_g15.cmake with REPORT=density) [US1] Create tests/cli/analyze_density.cmake and register `cli.analyze_density` in tests/cli/CMakeLists.txt (fixture cli_song): parse with `string(JSON ...)`: `analyze ref.mgproj` has a top-level `density` with schema mg.density_report/1 and each part entry has all four values; `analyze ref.mgproj --all` has no top-level `density`

## Phase 4: Polish

- [x] T011 (test-a1.log, test-a4.log, test-a5.log: feature tests and cli.analyze_all_metrics, core.metrics_identity_w1 passed) Run the CTest regex above through the build and test tokens; all pass (SC-003: `cli.analyze_all_metrics` and `cli.r6_studio_analyze_seeds` goldens unchanged)

## Dependencies

T001 → T002 → T003 → T004; T005-T007 after T004; T008 after T007; T009 after T004; T010 after T009; T011 last.
T009 shares cmdAnalyze with MG-3000, 3003, 3027, 3041, 3042 and 3043: insert after the last of their keys present at merge; tests parse keys, so order does not matter.

## Implementation Strategy

About 1.5-2 hours, no split (the studio display is MG-3045-gui). MVP = T002-T008.
