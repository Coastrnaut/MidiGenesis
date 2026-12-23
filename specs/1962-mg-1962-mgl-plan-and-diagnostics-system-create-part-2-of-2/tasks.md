# Tasks: Theme bar count leaves out the upbeat (MG-1962)

**Input**: Design documents from `specs/1962-mg-1962-mgl-plan-and-diagnostics-system-create-part-2-of-2/`
**Tests**: requested by the acceptance criterion (`mgl.lint_pickup`).

## Phase 1: Setup

- [X] T001 Register the check program `lint_pickup_check` (mg_test_program on mg_core_tests, linked to mg_core) and the test `mgl.lint_pickup` (PASS_REGULAR_EXPRESSION "lint_pickup_check: OK") in tests/mgl/CMakeLists.txt

## Phase 2: Foundational

(none: the rule and its inputs exist)

## Phase 3: User Story 1 - A correct theme with an upbeat lints clean (P1)

**Independent test**: the two pickup examples lint with no bar-sum and no bar-line finding.

- [X] T002 [US1] Write tests/mgl/lint_pickup_check.cpp: parse and lint (mgl::parseText, mgl::lintPlan) the example `PICKUP 1/4`, one 4/4 section, `THEME M { PICKUP 1/4; MOTIF G4 C5 E5 G5 C6 }` played by a track, with and without `RHYTHM 1/4 1/4 1/4 1/4 1/4`; require 0 `lint.theme.bar_sum` and 0 `lint.theme.barline_crossing` findings
- [X] T003 [US1] In src/mgl/lint.cpp checkThemeBars compute the upbeat (sum of the first upbeatItems lengths) before the bar-sum check; no finding when (total - upbeat)/bar or total/bar is a whole number ("body" and "total" of data-model.md)

## Phase 4: User Story 2 - Real bar-sum problems are still found (P1)

**Independent test**: a short pickup theme is warned with the after-the-upbeat words; a 5/4 theme without upbeat keeps its message byte for byte.

- [X] T004 [US2] In src/mgl/lint.cpp, for a theme with an upbeat that fails both, report `lint.theme.bar_sum` with "THEME M lasts B whole notes after its U upbeat, which is not a whole number of L-whole-note bars" and the hint counted on B (contracts/lint-bar-sum.md); themes without an upbeat keep the old message and hint
- [X] T005 [US2] Extend tests/mgl/lint_pickup_check.cpp: `THEME M { PICKUP 1/4; MOTIF G4 C5 E5 }` gets exactly 1 bar-sum finding with the new words; a 5/4 theme without upbeat gets the old message word for word ("THEME M lasts 5/4 whole notes, which is not a whole number of 1-whole-note bars"); planted fault: the pickup example's notes without the theme PICKUP item (the upbeat counted in the bars) must still be warned

## Phase 5: Polish

- [X] T006 Build mg_core_tests and midigenesis through the build token; run `ctest -R "^(mgl\.lint_pickup|mgl\.lint|core\.mgl_lint|r6\.mgl\.fixits)"` plus the mgl test folder's tests; confirm no golden file changes
- [X] T007 Write specs/1962-mg-1962-mgl-plan-and-diagnostics-system-create-part-2-of-2/evidence/run.md (commands, results, planted fault)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 (one source file and one test file; no parallel work).

## Implementation Strategy

US1 is the MVP (the reported false warning); US2 keeps the real warnings and pins old output.
