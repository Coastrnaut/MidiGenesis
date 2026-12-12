# Tasks: Band scope stated when whole-piece bands meet single-role targets (MG-1272)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md)

## Phase 1: Setup

- [ ] T001 Group note: the report change is regenerated into docs/lab/cycles/ once with MG-1261/1262/1265

## Phase 2: Foundational

- [ ] T002 Declare `struct LabBandScope { std::string scope; bool warn = false; };` and `LabBandScope labBandScope(const std::string& origin, std::optional<TrackRole> material)` in include/midigenesis/generators/discovery_lab.h (origin starting "calibrated:" -> scope "whole_piece"; otherwise "as_stated"; warn = whole_piece and material is a single role)
- [ ] T003 Implement it in src/generators/discovery_lab.cpp; add `std::string scope;` to `LabTarget` and `std::vector<std::string> scopeWarnings;` (metric names) to `LabReport`, filled in `runLabCycle` with the brief's role

## Phase 3: User Story 1 - warn on single-role targets (P1)

**Independent test**: `catalog.lab_band_scope` replays c02 (bass), c03 (drums), c01 (lead) and finds the warning for each calibrated target.

- [ ] T004 [US1] JSON: each target gains `"scope"`; the report gains `"scopeWarnings"` with `metric`, `origin`, `role` in `labReportJson`
- [ ] T005 [US1] Markdown: targets table gains a `Scope` column (`scope=<scope>`) and, under the table, one line per warning: "Warning: `<metric>` uses a whole-piece band (<origin>, scope=whole_piece) on single-role material (<role>); the band was measured on whole pieces, not on one <role> track." in `labReportMarkdown`
- [ ] T006 [US1] `lab_tool band-scope ROOT` in tests/tools/lab_tool.cpp: c02, c03, c01 each warn for every calibrated target; planted "bass only" stand-in (warn only for bass) must be caught by the c03 and c01 replays; exit 0/1 naming the failed expectation

## Phase 4: User Story 2 - no warning where the band fits (P2)

**Independent test**: the same command finds `scope=whole_piece` and no warning for whole-song material, and no warning for c04 explicit bands.

- [ ] T007 [US2] In the same command: `labBandScope("calibrated:pop_rock", std::nullopt)` gives whole_piece and no warning; c04 replay has scope as_stated and no warning; planted "warn on every run" stand-in must be caught by both
- [ ] T008 [US2] Register CTest `catalog.lab_band_scope` in tests/catalog/CMakeLists.txt

## Phase 5: Polish

- [ ] T009 Regenerate committed cycles (group step); run `catalog.lab_band_scope`, `catalog.discovery_lab`; record results in specs/1272-.../evidence.md

## Dependencies

T002-T003 first; US1 then US2 (same command file); T009 last.

## Implementation strategy

MVP = US1 (warnings); US2 adds the negative cases and planted defect.
