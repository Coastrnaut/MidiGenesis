# Tasks: MG-3042 Dynamics shown per part, from velocity and controllers

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/dynamics-report.md](contracts/dynamics-report.md)

**Tests**: requested (FR-006, SC-001..SC-005).

**CTest regex** (feature and touched areas):
`^(analysis\.dynamics_report_(swell|accents|levels|planted)|cli\.analyze_dynamics|cli\.analyze(_all_metrics|_melody_source)?|cli\.r6_seam_metrics_in_analyze|cli\.open_notes|mgl\.genre\.kept_and_checked|analysis\.playing_(report|articulation)|core\.metrics_identity_w1|governance\.r6_test_honesty)$`

**Planted faults** (each one edit of the real report; `analysis.dynamics_report_planted` must reject all three):
- PF-1: the strings part of US1 with `swell` set to "none" (the controller-carried swell marked absent).
- PF-2: the piano's `accent_steps` of US2 replaced by the count over piano and drum onsets merged in time order (an accent measured across instruments).
- PF-3: `levels.within_role` removed and its part entries appended to `levels.cross_role` (within- and cross-role levels merged).

## Phase 1: Setup

- [x] T001 (read while building; build-2.log) Read include/midigenesis/analysis/playing_report.h, src/analysis/playing_report.cpp:158-200, include/midigenesis/core/score.h:33-64, include/midigenesis/core/time.h:76-90 (`tickToBar`), src/cli/main.cpp:1040-1050 and tests/analysis/playing_report_check.cpp

## Phase 2: Foundational

- [x] T002 (build-2.log rc 0) Create include/midigenesis/analysis/dynamics_report.h (MG-3042 comment, contract path, Qt-free, "read by no CHART, range, score or gate"): `DynamicsPart{part, role, notes, meanVelocity, swell, velocityReadings, controllerReadings, accentSteps}`, `RoleLevel{role, meanVelocity}`, `WithinRole{role, std::vector<std::pair<std::string,double>> parts, spread}`, `DynamicsReport{parts, leftOut, withinRole, crossRole, crossRoleSpread; bool empty() const}`, `DynamicsReport dynamicsReport(const Composition&)`, `Json dynamicsReportToJson(const DynamicsReport&)` (schema "mg.dynamics_report/1", keys as in the contract)
- [x] T003 (test-a1.log: analysis.dynamics_report_swell passed) In src/analysis/dynamics_report.cpp write the run rule helper: readings in order; a run is a maximal stretch with no step against its direction (equal steps allowed); swell when some run has ">= 3 readings and |last - first| >= 16" (data-model.md)

## Phase 3: User Story 1 - Swell carrier (P1)

**Goal**: velocity / controller / both / none per part. **Independent Test**: `analysis.dynamics_report_swell`.

- [x] T004 (test-a1.log: analysis.dynamics_report_swell passed) [US1] In src/analysis/dynamics_report.cpp: per track with notes (score order; tracks without notes go to `leftOut`), velocity readings = mean velocity of notes starting in each bar (`tickToBar(note.start).bar`), a bar without notes ends the series and starts a new one; controller readings = for CC 7 and CC 11 separately (`ControlType::ControlChange`, `a` = 7 or 11), the value `b` in force at the end of each bar (the last event of that controller with tick < `barToTick(bar + 1)`) from the first note's bar to the last note's bar (no reading before the controller's first event); `swell` = "velocity" | "controller" | "both" | "none"
- [x] T005 (test-a1.log: analysis.dynamics_report_swell passed) [P] [US1] Create tests/analysis/dynamics_report_check.cpp case `swell`: 4/4, 480 ticks per quarter; parts (a) Strings flat velocity 80, CC11 40/60/80/100 at bars 1-4 -> "controller"; (b) velocity 60/75/90/105 per bar, no controller -> "velocity"; (c) flat 80, no controller -> "none"; (d) (b) plus CC11 as (a) -> "both"; plus a CC7 event after the last note changes nothing; a track with no notes is in `leftOut`

## Phase 4: User Story 2 - Accent steps within a part (P2)

**Independent Test**: `analysis.dynamics_report_accents`.

- [x] T006 (test-a1.log: analysis.dynamics_report_accents passed) [US2] In src/analysis/dynamics_report.cpp: per part, onsets in time order (notes with the same start = one onset at the loudest velocity); `accentSteps` = onsets at least 12 louder than the previous onset of the same part
- [x] T007 (test-a1.log: analysis.dynamics_report_accents passed) [US2] Add case `accents`: piano steady 60 (eighths) and drums steady 110 on the off-eighths -> 0 and 0; piano alternating 60/90 over 8 onsets -> 4; a chord (60, 62, 90 at one start) after a 60 counts as one step

## Phase 5: User Story 3 - Within-role and cross-role levels (P3)

**Independent Test**: `analysis.dynamics_report_levels`.

- [x] T008 (test-a1.log: analysis.dynamics_report_levels passed) [US3] In src/analysis/dynamics_report.cpp: `meanVelocity` per part; `withinRole` for each role with >= 2 parts with notes (parts with their means, spread = max - min); `crossRole` per role with a part with notes in TrackRole order with the note-weighted mean; `crossRoleSpread` = max - min (0 with one role)
- [x] T009 (test-a1.log: analysis.dynamics_report_levels passed) [US3] Add case `levels`: Gtr 1 (8 notes at 70), Gtr 2 (8 at 90), Bass (8 at 100) -> within_role guitar spread 20; cross_role bass 100 then guitar 80, spread 20; a one-role song -> cross_role one entry, spread 0, no within_role entry

## Phase 6: Polish

- [x] T010 (test-a4.log: cli.analyze_dynamics passed, schema checked) Write `dynamicsReportToJson` per contracts/dynamics-report.md (about text, schema, parts, left_out, levels.within_role, levels.cross_role, levels.cross_role_spread)
- [x] T011 (test-a1.log: analysis.dynamics_report_planted passed) Add case `planted` to tests/analysis/dynamics_report_check.cpp: a checker of the JSON against the rules recomputed from the song (swell per part, accent steps per part from that part's onsets only, within_role and cross_role kept apart with the expected entries) passes on the real report and rejects PF-1, PF-2 (on T007's song the merged count is above 0 while the real piano count is 0), PF-3; print "dynamics_report_check planted: OK" only when 3 of 3 are rejected
- [x] T012 (test-a1.log, four tests registered) Register `analysis.dynamics_report_swell|accents|levels|planted` in tests/analysis/CMakeLists.txt (pattern lines 3-10, PASS "dynamics_report_check <case>: OK", TIMEOUT 300); add the reviewed entry to tests/r6/end_user_paths/honesty-reasons.json
- [x] T013 (test-a4.log: cli.analyze_dynamics passed) In src/cli/main.cpp include dynamics_report.h and after line 1047 add `if (const auto d = analysis::dynamicsReport(c.value()); !all && !d.empty()) out["dynamics"] = analysis::dynamicsReportToJson(d);  // MG-3042`
- [x] T014 (test-a4.log: cli.analyze_dynamics passed; built as the shared tests/cli/analyze_reports_g15.cmake with REPORT=dynamics) Create tests/cli/analyze_dynamics.cmake and register `cli.analyze_dynamics` in tests/cli/CMakeLists.txt (fixture cli_song): `analyze ref.mgproj` output has `"dynamics"` with schema mg.dynamics_report/1; `analyze ref.mgproj --all` has no `"dynamics"`
- [x] T015 (test-a1.log, test-a4.log, test-a5.log: feature tests, cli.analyze_all_metrics and core.metrics_identity_w1 passed) Run the CTest regex above through the build and test tokens; all pass (SC-005: `cli.analyze_all_metrics` unchanged)

## Dependencies

T001 → T002 → T003 → T004 → T006 → T008 → T010 → T011 → T012; T005 after T004, T007 after T006, T009 after T008; T013 after T010; T014 after T013; T015 last.

## Implementation Strategy

About 2.5 hours, no split (the studio display is MG-3042-gui in the studio window slot). MVP = US1 (T002-T005, T010, T013).

## Convergence (outside read, gate 6, 2026-12-25)

- [x] T016 (t1.log: analysis.dynamics_report_accents passed) Notes that start together count as one onset (60, 62 and 90 after a 60: one step; so do 60, 75 and 90, which note by note are two), in `analysis.dynamics_report_accents`
- [x] T017 (t1.log: analysis.dynamics_report_swell passed) A CC7 event after the last note changes nothing, and controller events stored out of time order (a project file keeps them so) give the same reading: src/analysis/dynamics_report.cpp takes the latest by time; `analysis.dynamics_report_swell`
