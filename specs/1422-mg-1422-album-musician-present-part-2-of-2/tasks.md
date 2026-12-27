# Tasks: Boundary report with novelty proposals and the play range (MG-1422 part 2)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-album-boundaries.md
**Tests**: requested (AC-1 names `core.analysis.boundary_novelty_proposals`).

## Phase 1: Setup

- [X] T001 Register `core.analysis.boundary_novelty_proposals` (driver `boundary_report_check`, PASS_REGULAR_EXPRESSION "boundary_report_check: OK") in tests/analysis/CMakeLists.txt and a G147 driver `album_g147_check` with mode `boundaries` -> `cli.studio.album_boundaries` in tests/core/CMakeLists.txt; sorted rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv for the new tests the core filter drops

## Phase 2: Foundational (core, Qt-free)

- [X] T002 Add include/midigenesis/analysis/boundary_report.h and src/analysis/boundary_report.cpp: `BoundaryEntry`, `BoundaryReport` (schema mg.boundary_report/1, threshold 0.25, min distance 2), `boundaryReport(song)` reading the seam report at each declared boundary bar (section starts after the earliest, distinct, bar order) and the novelty curve at bar b (curve index b - 1); unknown novelty is null, never 0

## Phase 3: User Story 1 - Declared boundaries with their measures (P1)

- [X] T003 [US1] `boundaryReportJson` (sorted keys): boundaries with index, kind, bar, section_before/after, novelty, seams (values, unknown reasons, cadence), plus bars, analysed_bars, curve and statement, in src/analysis/boundary_report.cpp

## Phase 4: User Story 2 - Play the bars around a boundary (P1)

- [X] T004 [US2] `boundaryPlayRange(song, report, k, around)` via transport::planLoopRegion(song, b, b, around, around - 1) with "around outside 1..8" -> analysis.boundary.around and "k outside 1..n" -> analysis.boundary.select; `boundaryExcerpt` via analysis::cutBars of the range, in src/analysis/boundary_report.cpp
- [X] T005 [US2] Add `studio album boundaries` in src/cli/studio/studio_album_boundaries.cpp (--track, --select, --around, --out DIR, --overwrite, --album; side effect read; excerpt `boundary-<k>-bar-<b>.mid` only with --select and --out, refused inside the project or when it exists without --overwrite); register in src/cli/studio/studio_core.h and src/cli/studio/studio_commands.cpp; no seam pattern names in the CLI file

## Phase 5: User Story 3 - Proposed boundaries (P2)

- [X] T006 [US3] Proposals in `boundaryReport`: local peaks of the curve (end points against their one neighbour; a plateau of equal values within 1e-9 proposed once at its first bar), novelty >= 0.25, |b - d| >= 2 for every declared bar d, merged with declared entries in bar order and numbered 1..n, in src/analysis/boundary_report.cpp
- [X] T007 [US1] [US2] [US3] tests/analysis/boundary_report_check.cpp: three-section song (seam values equal the seam report's at bars 9 and 17, novelty equals the curve), one-section song with a change at bar 9 (proposed), selection of bar 17 gives bars 15-18 and an excerpt holding only notes of those bars from tick 0, clamping at bar 2, a song without sections, a 3-bar song (null novelty); planted reports rejected: no proposal, proposals only at declared bars, excerpt from bar 1
- [X] T008 [US2] tests/cli/studio/album_g147/album_g147_check.cpp mode `boundaries`: album with one MGL track; report, selection, excerpt written to the scratch folder only with --out, unknown track and bad --around refused, album and song unchanged (byte-identical album head before and after)

## Phase 6: Polish

- [X] T009 Build mg_core_tests, midigenesis_ws, midigenesis through the build token; run the two new tests
- [X] T010 Regenerate catalogues with cmake/regen_generated.cmake (command catalogue, CLI reference, studio.py api block, interface index) and check interface index 0 defects, test honesty OK, cmake script policy OK

## Dependencies

T001 -> T002 -> T003, T006 -> T004 -> T005 -> T007, T008 -> T009 -> T010. T007 and T008 can be written in parallel.

## Implementation Strategy

MVP = core report with proposals and play range (T002-T004, T006, T007); then the CLI and catalogues.

## Phase 7: Convergence

- [X] T011 Rebuild after the album boundaries output-schema fix, regenerate the catalogues, and pass core.r6_studio_catalog_schema and governance.interface_index per T010 (partial)
