# Tasks: the voicing of a song plan is heard (MG-1518)

## Phase 1: User Story 1 - the chords sound as the plan says (P1)

- [X] T001 [US1] Write the test case `voicing` in tests/core_standalone/mgl_heard_words_check.cpp and register `backlog.cap_0172.ac02_mgl_voicing_drop2_realised` in tests/mgl/CMakeLists.txt (FR-001 to FR-004, FR-006)
- [X] T002 [US1] Add `applyVoicing` to include/midigenesis/mgl/directives.h and src/mgl/directives.cpp (FR-001 to FR-003)
- [X] T003 [US1] Call it in src/mgl/compiler.cpp between TENSION and CADENCE, only when the harmony of the section has a voicing (FR-004, FR-006)

## Phase 2: User Story 2 - the plan check says when the word does nothing (P2)

- [X] T004 [US2] Warn in src/mgl/directives.cpp only without a chord part, and in src/mgl/compiler.cpp when no chord was voiced (FR-005)
- [X] T005 [US2] Change the tests and the lint fixture that expected the old warning: tests/core_standalone/mgl_tension_cadence_check.cpp, tests/unit/test_mgl_coverage.cpp, tests/fixtures/mgl/lint/rules/directive_no_effect_pos.mgl

## Phase 3: Texts and compile

- [X] T006 Change src/mgl/coverage.cpp and docs/mgl/grammar.md
- [ ] T007 Compile mg_core and mg_core_tests without warnings
- [ ] T008 Run the new and the changed tests (later, in the one full test run)

## Phase 4: Convergence

- [X] T009 Take the chord track out of the sample for lint.directive.no_effect in src/mgl/diagnostic_census.cpp per FR-005 (partial)
- [X] T010 Check in the case `voicing` of tests/core_standalone/mgl_heard_words_check.cpp that locked notes and the goal of a cadence win per FR-006 (partial)
