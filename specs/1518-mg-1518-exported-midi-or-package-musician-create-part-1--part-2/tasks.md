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
- [X] T007 Compile mg_core and mg_core_tests without warnings
- [x] T008 Run the new and the changed tests (later, in the one full test run) Done 2026-12-21: both feature tests pass.

## Phase 4: Convergence

- [X] T009 Take the chord track out of the sample for lint.directive.no_effect in src/mgl/diagnostic_census.cpp per FR-005 (partial)
- [X] T010 Check in the case `voicing` of tests/core_standalone/mgl_heard_words_check.cpp that locked notes and the goal of a cadence win per FR-006 (partial)

## Phase 5: Convergence

- [X] T011 [US3] Give the note mgl.compile.voicing_heard and the mark mgl.voicing in src/mgl/compiler.cpp, with their rows in src/mgl/diagnostic_registry.cpp and a sample in src/mgl/diagnostic_census.cpp per FR-007 (missing; reader, 2026-12-13)
- [X] T012 [US3] Give the note mgl.tx.voicing_region in regeneratePhrase, applied and in the dry run, in src/mgl/transaction.cpp per FR-008 (missing)
- [X] T013 [US3] Pass the notes on in src/workspace/legacy_import.cpp and in the proposal comparison of src/orchestration/workbench.cpp and src/gui/composer_workbench.cpp per FR-007, FR-008 (missing)
- [X] T014 [US3] Let buildMatch in src/mgl/replay.cpp answer different, and src/cli/studio/studio_reproduce.cpp name the reason, for a song without the mark per FR-009 (missing)
- [X] T015 Remove the finding about VOICING in src/orchestration/llm_song_plan.cpp per FR-010 (contradicts)
- [X] T016 [US3] Write the case announce in tests/core_standalone/mgl_heard_words_check.cpp, register backlog.cap_0172.ac02_voicing_change_announced in tests/mgl/CMakeLists.txt, and extend tests/cli/studio/reproduce/plan_replay_mcp_check.cpp per FR-007 to FR-009
- [X] T017 Regenerate resources/mgl/diagnostics.json and its digest in resources/MANIFEST.json per FR-007
- [X] T018 Change the note of the production voicing in src/mgl/grammar_export.cpp and the two grammar files with the language revision of MG-1409 per FR-010
- [X] T020 Planted failure in the case `voicing` of tests/core_standalone/mgl_heard_words_check.cpp: equal songs do not count as DROP2 per SC-001

T019 (new version of the AI texts) left this feature on 2026-12-21; it is a proposed follow-up in spec.md.

Ticked 2026-12-14: T007, T011, T012, T013, T014, T015, T016, T017, T018 are compiled (build b41 of f1f8c27c2, exit 0), not run. The tasks that run tests stay open.
