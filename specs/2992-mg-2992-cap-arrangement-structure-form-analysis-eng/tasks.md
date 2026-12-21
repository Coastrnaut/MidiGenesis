# Tasks: Section labels and the boundaries the notes show (MG-2992)

**Input**: Design documents from `/specs/2992-mg-2992-cap-arrangement-structure-form-analysis-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: named in the specification, one per acceptance criterion or more.
**Organization**: by user story.

## Phase 1: Setup

- [X] T001 Register the tests of the group in tests/cli/studio/reports/reports.cmake and include it from tests/CMakeLists.txt (shared by MG-2992, 3038, 3039, 3048, 3050)

## Phase 2: Foundational

- [X] T002 Add include/midigenesis/analysis/section_boundaries.h and src/analysis/section_boundaries.cpp: note changes from the note rows alone, each section with label, planned bar, boundary or `unknown` with a reason (FR-001..FR-006)

## Phase 3: User Story 1 - See where each section really starts

**Goal**: label and boundary per section
**Independent Test**: backlog.mg_2992.ac01_label_and_boundary

- [X] T003 [US1] Add `studio song sections` (schema `mg.studio.song_sections/1`) in src/cli/studio/studio_song_reports.cpp with its catalogue entry (FR-001, FR-002, FR-006, FR-008, FR-009)
- [X] T004 [US1] Write the test in tests/cli/studio/reports/song_plan_reports_check.cpp: found, found one bar beside, unknown, no notes, too short, a change without a section, no sections, nothing written

## Phase 4: User Story 2 - Trust the report

**Goal**: a false report is never shown
**Independent Test**: backlog.mg_2992.ac01_false_report_refused

- [X] T005 [US2] Add `verifySectionBoundaries` in src/analysis/section_boundaries.cpp and refuse a false report with `studio.report.false` (FR-007)
- [X] T006 [US2] Write the test with every planted fault in tests/cli/studio/reports/song_plan_reports_check.cpp

## Phase 5: Polish

- [X] T007 Regenerate the interface index, the command catalogue and reference, the parity report, scripts/experiments/studio.py and the dropped-test rows (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [X] T008 Put the old behaviour back, show that the tests fail, restore it and record the result in quickstart.md

## Dependencies and order

Phase 1 and 2 first, then the stories in order; polish last. The two test tasks can be written beside the code.

## Implementation strategy

The first story alone is usable (minimum version). Each later story adds to it without changing it.
