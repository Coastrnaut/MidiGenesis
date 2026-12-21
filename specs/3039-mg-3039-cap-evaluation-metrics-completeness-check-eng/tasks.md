# Tasks: Completeness check of a song against its plan (MG-3039)

**Input**: Design documents from `/specs/3039-mg-3039-cap-evaluation-metrics-completeness-check-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: named in the specification, one per acceptance criterion or more.
**Organization**: by user story.

## Phase 1: Setup

- [ ] T001 Register the tests of the group in tests/cli/studio/reports/reports.cmake and include it from tests/CMakeLists.txt (shared by MG-2992, 3038, 3039, 3048, 3050)

## Phase 2: Foundational

- [ ] T002 Add include/midigenesis/analysis/plan_completeness.h and src/analysis/plan_completeness.cpp: planned places from the plan's timeline and arrangement, states `sounding`, `planned_rest`, `gap`, reasons in the fixed order section_missing, part_missing, part_muted, no_notes (FR-001..FR-004, FR-006, FR-007)

## Phase 3: User Story 1 - See what of the plan is missing

**Goal**: every planned place has one line
**Independent Test**: backlog.mg_3039.ac01_every_planned_place

- [ ] T003 [US1] Add `studio song completeness` (schema `mg.studio.song_completeness/1`) in src/cli/studio/studio_song_reports.cpp with its catalogue entry (FR-006..FR-009)
- [ ] T004 [US1] Write the test in tests/cli/studio/reports/song_plan_reports_check.cpp: a song with all states, no plan, a plan kept for reference, nothing written

## Phase 4: User Story 2 - Trust the report

**Goal**: a false report is never shown
**Independent Test**: backlog.mg_3039.ac01_false_report_refused

- [ ] T005 [US2] Add `verifyCompleteness` in src/analysis/plan_completeness.cpp and refuse a false report with `studio.report.false` (FR-005)
- [ ] T006 [US2] Write the test with every planted fault in tests/cli/studio/reports/song_plan_reports_check.cpp

## Phase 5: Polish

- [ ] T007 Regenerate the interface index, the command catalogue and reference, the parity report, scripts/experiments/studio.py and the dropped-test rows (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [ ] T008 Put the old behaviour back, show that the tests fail, restore it and record the result in quickstart.md

## Dependencies and order

Phase 1 and 2 first, then the stories in order; polish last. The two test tasks can be written beside the code.

## Implementation strategy

The first story alone is usable (minimum version). Each later story adds to it without changing it.
