# Tasks: Fallback engine announced per section (MG-1696 AC-1)

**Input**: plan.md, spec.md, contracts/fallback-notice.md, data-model.md

## Phase 1: Foundational

- [X] T001 Add `shell::fallbackNoticeLines(const gen::ComposeReport&)` with the contract wording (played and silent lines, report order, empty report -> empty list) in include/midigenesis/shell/fallback_notice.h and src/shell/fallback_notice.cpp (Qt-free, mg_core)
- [X] T002 [P] Add wording checks (played line, silent line, empty report) to tests/core_standalone/shell_simple_check.cpp

## Phase 2: User Story 1 - The person learns which engine really played (P1)

**Independent test**: `backlog.cap_0247.ac01_fallback_engine_announced_per_section` (offscreen, offline).

- [X] T003 [US1] MainWindow::startComposeJob takes an optional shared line list; composeAsync and the two AI plan routes call composeSong with a ComposeReport and fill it; on a `done` job the window stores the lines (`fallbackNotices()`), posts each as a notice and adds the count to the status line; failed or cancelled jobs clear them, in src/gui/mainwindow.h and src/gui/mainwindow.cpp
- [X] T004 [P] [US1] ProofEPanel offline Write appends the lines to its result text in src/gui/brief_editor.cpp
- [X] T005 [US1] Offscreen test `test_fallback_announced` slots announcedPerSection (progressive_trance, intro 2 bars + verse 8, Lead override af_rondo, seed 3: one intro line names af_rondo and the engine that played, status says the count) and noFallbackNoLine (same request without override: no line) in tests/gui/test_fallback_announced.cpp
- [X] T006 [US1] Register `backlog.cap_0247.ac01_fallback_engine_announced_per_section` (RESOURCE_LOCK qt-offscreen, offscreen environment) in tests/qt/CMakeLists.txt

## Phase 3: Polish

- [X] T007 Build mg_studio_tests and the core check; run the new test, the shell check, `^gui\.` studio suites touched, and `^governance\.(interface_index|r6_test_honesty)$`; add any dropped-list row the core filter needs (tests/governance/gate_core_step/core-step-dropped-tests.tsv)

## Dependencies

T001 -> T002, T003, T004; T003 -> T005 -> T006 -> T007. T002 and T004 can run beside T003.

## Strategy

MVP is the whole of US1 (one acceptance criterion).
