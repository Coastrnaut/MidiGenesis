# Tasks: Originality alerts (MG-3348)

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/3348-mg-3348-full-review-group-draft-07a/

## Phase 2: User Story 1 - one alert says everything (P1)

Independent test: core.screen_alerts, cli.r6_studio_screen

- [x] T002 [US1] Declare screenAlertsJson(report, stage), checkScreenAlert(alert) and kScreenAlertsSchema "mg.screen.alerts/1" in include/midigenesis/analysis/screen_alerts.h (stage 1..64 bytes, no control characters)
- [x] T003 [US1] Implement them in src/analysis/screen_alerts.cpp: one alert per match with hit or run_hit, passages from match.passage (or not located with its reason), features, reference set from report.sources, threshold, stage, text; codes screen.alert.report/stage/passage/feature/reference_set/threshold
- [x] T004 [US1] Add `--alerts` (boolean param) and the `alerts` output field to src/cli/studio/studio_screen.cpp, stage "studio screen"
- [x] T005 [US1] Write tests/core_standalone/screen_alerts_check.cpp and tests/screen_alerts.cmake (core.screen_alerts), include it from tests/CMakeLists.txt; planted: 5 incomplete alerts, a bad stage, a non-report, a no-hit report
- [x] T006 [US1] Add an `--alerts` block to tests/cli/studio/screen/r6_studio_screen.cmake (2 alerts, stage, threshold, reference set; default output still equals the golden)

## Phase 3: Polish

- [x] T007 Reconfigure, build mg_core_tests, midigenesis_ws, midigenesis_studio_core; regenerate the command catalog, CLI reference and interface index; run the quickstart regex and record results
- [x] T008 Delete RESUME.md

## Dependencies

T002 -> T003 -> T004/T005 -> T006 -> T007.
