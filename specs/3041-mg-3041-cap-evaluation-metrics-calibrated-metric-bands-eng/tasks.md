# Tasks: MG-3041 Every metric shown for each role of a song

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/by-role.md](contracts/by-role.md)

**Tests**: requested (FR-006, SC-001..SC-004).

**CTest regex** (feature and touched areas):
`^(analysis\.role_metrics_(split|equal|planted)|cli\.analyze_by_role|cli\.analyze(_all_metrics|_melody_source)?|cli\.r6_studio_analyze_seeds|cli\.r6_seam_metrics_in_analyze|core\.r6_registry_report|core\.metrics_identity_w1|governance\.r6_test_honesty)$`

**Planted faults** (each one edit of the real report; `analysis.role_metrics_planted` must reject all three):
- PF-1: one metric id removed from the lead entry.
- PF-2: one lead entry's `value` changed so it differs from `listedMetricValues` of the lead-only song.
- PF-3: `unknown` set to false on one drums entry that is unknown.

## Phase 1: Setup

- [x] T001 (read while building; build-2.log) Read include/midigenesis/analysis/registry_report.h:24-41, include/midigenesis/analysis/analysis.h:56 (`computeMetricsLegacyV1`), src/cli/main.cpp:155,234,956-1012, include/midigenesis/core/score.h:43-46,122-146 and tests/analysis/playing_report_check.cpp

## Phase 2: Foundational

- [x] T002 (build-2.log rc 0) Create include/midigenesis/analysis/role_metrics.h (MG-3041 comment, contract path, Qt-free, values never read by the CHART, ranges or scores): `RoleSong{std::string role; std::vector<std::string> parts; int notes; Composition song;}`, `std::vector<RoleSong> roleOnlySongs(const Composition&)`, `ListedMetric{id, value, unknown, confidence, explanation}`, `std::vector<ListedMetric> listedMetricValues(const Composition&)`, `Json roleMetricsJson(const Composition&)` (the `byRole` array)
- [x] T003 (test-a1.log: analysis.role_metrics_equal passed) Create src/analysis/role_metrics.cpp: `listedMetricValues` = each `registryReport(c).values` entry in registry order, replaced by the `computeMetricsLegacyV1(c)` entry of the same id when one exists (the `--all` assembly of src/cli/main.cpp:1008-1011 without `--melody-track`); `roleMetricsJson` = one object per RoleSong: role, parts, notes, `rules` "default", `metricCount`, `metrics` {id: {value, unknown, confidence, explanation}} (the `--all` entry shape and key order) from `listedMetricValues(role.song)`; `roleOnlySongs` = for each TrackRole in enum order with at least one track, a copy of `c` whose `tracks` keep only that role's tracks in score order (every other field copied), `parts` = their names, `notes` = their note count ("Built only for roles with at least one track; order = TrackRole order" — data-model.md)
- [x] T004 (test-a5.log: cli.analyze_all_metrics, cli.r6_studio_analyze_seeds, core.metrics_identity_w1 passed) Refactor src/cli/main.cpp cmdAnalyze `--all` branch (lines ~1008-1012) to fill `m` from `analysis::listedMetricValues(c.value())` when no `--melody-track` is given, keeping the current code path for `--melody-track`; `metricCount` stays `registryReport(...).values.size()`; output bytes unchanged (guarded by `cli.r6_studio_analyze_seeds` goldens and `cli.analyze_all_metrics`)

## Phase 3: User Story 1 - Each metric for each role (P1)

**Goal**: `analyze --by-role` lists every metric for every role present.
**Independent Test**: `analysis.role_metrics_equal` and `cli.analyze_by_role` on the planted 3-role song.

- [x] T005 (test-a4.log: cli.analyze_byRole passed) [US1] In src/cli/main.cpp add `by-role` to analyze's flag list (line 155) and to its usage line (line 234: "--by-role: every catalogue metric for each role's parts alone"); in cmdAnalyze, when `a.has("by-role")`, set `out["byRole"] = analysis::roleMetricsJson(c.value())`; nothing else changes
- [x] T006 (test-a1.log: analysis.role_metrics_split passed) [P] [US1] Create tests/analysis/role_metrics_check.cpp case `split`: the planted song (8 bars, C major, 4/4, C-Am-F-G twice, sections A 1-4 and B 5-8; Drums on channel 9 with kick and snare eighths, Bass roots and fifths in quarters, Lead stepwise eighths): 3 RoleSongs in order drums, bass, lead, each keeping only its track and the same chords, sections, key, time map; a song with one role gives one RoleSong equal to the song; a song with no tracks gives none; a role whose only track has no notes is kept with notes 0
- [x] T007 (test-a1.log: analysis.role_metrics_equal passed) [US1] Add case `equal`: for each RoleSong, `listedMetricValues(role.song)` has the same count and ids, in the same order, as `listedMetricValues(c)`; for the lead, entries equal those of a hand-built lead-only song; at least one drums entry that needs pitched notes is unknown with a non-empty explanation
- [x] T008 (test-a1.log, three tests registered and passed) [US1] Register in tests/analysis/CMakeLists.txt (pattern lines 3-10) `analysis.role_metrics_split` and `analysis.role_metrics_equal` (PASS "role_metrics_check <case>: OK", TIMEOUT 300); add the reviewed entry to tests/r6/end_user_paths/honesty-reasons.json
- [x] T009 (test-a4.log: passed as cli.analyze_byRole, now registered under the task's name cli.analyze_by_role; the shared tests/cli/analyze_reports_g15.cmake with REPORT=byRole) [US1] Create tests/cli/analyze_by_role.cmake and register `cli.analyze_by_role` in tests/cli/CMakeLists.txt (fixture cli_song): `analyze ref.mgproj --by-role` has `byRole` with one entry per role of ref.mgproj and each entry's `metrics` key count equal to `metricCount` of `analyze ref.mgproj --all`; `analyze ref.mgproj` and `analyze ref.mgproj --all` outputs contain no `byRole` (value equality is proved in core by T007, and `--all` itself is built from `listedMetricValues` after T004)
- [x] T010 (docs/cli/README.md paragraph in commit 6581ee92f4; no test applies) [P] [US1] Add one paragraph on `--by-role` to docs/cli/README.md near the analyze options (line ~471): what it lists, that values are the same metrics on a role-only song, that they are not read by the CHART, ranges or scores

## Phase 4: Polish

- [x] T011 (test-a1.log: analysis.role_metrics_planted passed) Add case `planted` to tests/analysis/role_metrics_check.cpp: a checker of `roleMetricsJson(c)` (every id of `listedMetricValues(c)` present per role; each entry equal to `listedMetricValues(role.song)`; unknown flags equal) passes on the real report and rejects PF-1, PF-2, PF-3; print "role_metrics_check planted: OK" only when 3 of 3 are rejected; register `analysis.role_metrics_planted`
- [x] T012 (test-a1.log, test-a4.log, test-a5.log) Run the CTest regex above through the build and test tokens; all pass (SC-004: `cli.r6_studio_analyze_seeds` and `cli.analyze_all_metrics` unchanged)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T009; T006, T007 after T003 ([P] with T004/T005); T008 after T007; T010 [P] after T005; T011 after T007; T012 last.

## Implementation Strategy

One story, about 2 hours, no split (MG-3041-gui for the studio window slot is separate). MVP = T002..T009.

## Convergence (outside read, gate 6, 2026-12-25)

- [x] T013 (t1.log: analysis.role_metrics_equal passed) Every entry of byRole for lead, drums and bass equals the entry of a hand-built song that holds only that role (value, unknown, confidence, explanation), in `analysis.role_metrics_equal`
- [x] T014 (t1.log: compiled and analysis.role_metrics_* passed) include/midigenesis/analysis/role_metrics.h names contracts/by-role.md
