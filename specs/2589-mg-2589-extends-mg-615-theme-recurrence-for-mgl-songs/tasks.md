# Tasks: Within-section and cross-section theme recurrence (MG-2589)

**Input**: spec.md, plan.md, data-model.md, contracts/theme-check-recurrence.md
**Tests**: requested (spec US1 names backlog.r8_316.ac01)

## Phase 1: Setup

- [x] T001 Confirm the slot builds mg_core_tests and the existing core.theme_check test passes before the change (tests/core/CMakeLists.txt)

## Phase 2: Foundational

- [x] T002 Add the fields of data-model.md to ThemeSection ("withinRepeats: max(0, statements - 1)"), ThemeResult (optional withinSectionRepeats, sectionsWithRepeats, crossSectionReturns, crossSectionReturnShare "returns / (song sections - 1); empty for one section") and ThemeCheckReport (optional mainWithinSectionRepeats, mainCrossSectionReturns) in include/midigenesis/analysis/theme_check.h

## Phase 3: User Story 1 - Tell a repeated hook from a returning theme (P1)

**Goal**: the report separates within-section repeats from cross-section returns. **Independent test**: backlog.r8_316.ac01.

- [x] T003 [US1] Write the planted test (song A: four statements in one of four sections; song B: one per section; non-checkable one-note theme; one-section song; existing fields unchanged; determinism) in tests/core_standalone/mg2589_theme_recurrence_split_check.cpp, printing "mg2589_theme_recurrence_split_check: OK"
- [x] T004 [US1] Register backlog.r8_316.ac01 (mg_core_tests driver, PASS_REGULAR_EXPRESSION, TIMEOUT 300) in tests/core/CMakeLists.txt
- [x] T005 [US1] Compute the values in themeCheck (per section, per checkable theme, main theme) in src/analysis/theme_check.cpp, counting statements exactly as today (FR-004)
- [x] T006 [US1] Write the contract's JSON fields in themeCheckJson in src/analysis/theme_check.cpp (null when not checkable)
- [x] T007 [US1] Update the header comment of include/midigenesis/analysis/theme_check.h to name MG-2589 and the split

## Phase 4: Polish

- [x] T008 Add dropped-list / honesty rows when governance requires them (tests/governance/gate_core_step/core-step-dropped-tests.tsv, tests/r6/end_user_paths/honesty-reasons.json)
- [x] T009 Build mg_core_tests and run `^(backlog\.r8_316\.ac01|core\.theme_check)$`; confirm the planted revert (fields absent) fails the new test

## Dependencies

T001 -> T002 -> (T003, T004) -> T005 -> T006 -> T007 -> T008 -> T009. T003 and T004 can run in parallel with T005 once T002 is done.

## Implementation Strategy

MVP = US1 (the whole feature).
