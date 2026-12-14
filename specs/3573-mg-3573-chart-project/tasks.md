# Tasks: Studio project from an MG Chart (MG-3573)

**Input**: specs/3573-mg-3573-chart-project/
**Tests**: requested (written and compiled, not run: BUILD-1000)

## Phase 1: Setup

- [X] T001 Declare the metadata keys (`mgchart.source`, `mgchart.source_sha256`, `mgchart.dialect`, `mgchart.timing`, `mgchart.writer`), chartEnvelope, importChart, chartSourceOf, setPlacementOption, copyPatternForPlacement, commitChartEdit and checkAiChartNotes in include/midigenesis/workspace/chart_project.h

## Phase 2: Foundational

- [X] T002 Implement chartEnvelope (writer non-empty else chart.project.writer; compileChart; toComposition; metadata keys; envelopeFromScore) and chartSourceOf (chart.project.no_source) in src/workspace/chart_project.cpp

## Phase 3: User Story 1 - Open a chart as a song version (P1)

- [X] T003 [US1] Implement importChart (snapshot of the branch, ChangeRequest kind manual_edit, reason "MG Chart import", person's import actor) in src/workspace/chart_project.cpp
- [X] T004 [US1] Write tests: import of industrial-035 gives 26 tracks, exact text and hash in metadata, every note's motif id starts with "chart:"; reopen gives the same head content hash; a non-building chart stores nothing and returns chart.expand.unknown_drum_pitch; empty writer gives chart.project.writer, in tests/mgl/chart_project_check.cpp

## Phase 4: User Story 2 - Edit one placement (P1)

- [X] T005 [US2] Implement placement location (readChart, the placement id's line, the reader's item split, first word = pattern) and setPlacementOption ("up" | "vel" only, else chart.project.option; replace the value of an existing key= word or append " key=value"; chart.project.no_occurrence) in src/workspace/chart_project.cpp
- [X] T006 [US2] Implement copyPatternForPlacement (block = PAT line up to the next PAT, SECTION, LAYER or END OF SONG statement line; verbatim copy with the name word replaced by "<pattern>_<n>", smallest unused n from 2; inserted after the block; only the placement's pattern word renamed) in src/workspace/chart_project.cpp
- [X] T007 [US2] Implement commitChartEdit (chartEnvelope of the new text, keep writer, kind manual_edit by the caller) in src/workspace/chart_project.cpp
- [X] T008 [US2] Write tests: transposing one placement of a pattern used twice raises only that placement's notes by 2; text prefix and suffix around the edit are byte-identical; the private copy leaves the rebuilt MIDI bytes unchanged; reopen and re-export equal compileChart of the saved text; undo gives the import's content hash; unknown placement gives chart.project.no_occurrence, in tests/mgl/chart_project_check.cpp

## Phase 5: User Story 3 - AI-written notes protected (P1)

- [X] T009 [US3] Implement checkAiChartNotes (base notes with motif id "chart:" in a score with mgchart.writer; altered = missing by id or start, duration, pitch, velocity or motif id differ; allowed: approval, merge, undo, redo, restore by the person, chart edit with kept provenance and a different source hash, interactive person's manual or lock edit; else ws.service.ai_notes_protected naming the count and the first event) in src/workspace/chart_project.cpp
- [X] T010 [US3] Call checkAiChartNotes in WorkspaceService's commit checks after the declared-scope check in src/workspace/service.cpp
- [X] T011 [US3] Write tests: a non-interactive (engine) manual edit changing one chart note's velocity is refused with ws.service.ai_notes_protected and the head is unchanged; an agent patch on a draft branch is refused the same way; the same score as an approval by the person is stored; adding a new track without touching chart notes by a non-interactive caller is stored, in tests/mgl/chart_project_check.cpp

## Phase 6: Polish

- [X] T012 Register core.chart_project (mg_core_tests chart_project_check, fixture folder, PASS_REGULAR_EXPRESSION "chart_project_check: OK") in tests/mgl/CMakeLists.txt
- [X] T013 Re-configure and compile mg_core_workspace and chart_project_check through cmake/build_token.cmake (QUIET checked)

## Dependencies

T001 → T002 → US1 (T003-T004) → US2 (T005-T008) and US3 (T009-T011, independent of US2 except the test file) → T012-T013.

## Parallel examples

T005-T006 (text edits) and T009 (protection) touch different functions of the same file; write them in sequence, compile once.

## Implementation strategy

MVP is US1 + US3 (version plus protection, the owner's rule); US2 completes the editing promise.

## Notes (implement, 2026-12-14)

- T007 includes analysis C1: a re-read with more problems than the head's text refuses with chart.project.problems.
- T013: configure rc=0; build c3573-b1 (`mg_core_workspace chart_project_check`) rc=0, token 2/4, no warnings. The module-edge table already has workspace -> mgl. core.chart_project was written, not run (BUILD-1000).
- Extra metadata key `mgchart.build_date` keeps the credit date so a chart edit rebuilds with the import's options.

## Phase 7: Convergence

- [X] T014 Assert the failed import returns chart.expand.unknown_drum_pitch and leaves the head revision unchanged in tests/mgl/chart_project_check.cpp per US1 edge case / T004 (partial)

## Phase R: Second-reader fixes (2026-12-14)

- [X] T101 M2: dropping or changing mgchart.writer counts as altering the AI notes (same allow-list) in src/workspace/chart_project.cpp; core.chart_project checks the two-step bypass (strip the writer, then rewrite a note) per FR-010a
- [X] T102 L1: notes are compared with their track, so a note moved to another track is altered, in src/workspace/chart_project.cpp; core.chart_project checks it per FR-010a
