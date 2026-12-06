# Tasks: Test-suite honesty and end-user failure-path tests (MG-835)

**Input**: plan.md, research.md, data-model.md, contracts/tests.md, quickstart.md
**Tests**: test-first. The four named tests (governance.r6_test_honesty, cli.r6_exit_codes_exact,
gui.r6_end_user_failure_paths, cli.r6_end_user_failure_paths) are registered before their implementation.

## Phase 1: Setup

- [X] T001 Commit the SMF edge fixtures in tests/r6/end_user_paths/edge/ (sysex, lyric_meta, unmatched_note_off, dangling_note_on, zero_tempo) and add tests/r6/end_user_paths/README.md naming every file of the folder

## Phase 2: Foundational

- [X] T002 Write tests/r6/end_user_paths/expect_exit.cmake: `-DCMD=<list> -DCODE=N -DMESSAGE=<regex> [-DPLANT_CODE=M]`; fails with message(FATAL_ERROR) unless the exit code equals CODE (or PLANT_CODE substitutes the observed code) and stdout plus stderr match MESSAGE; prints `expect_exit: OK <code>`

## Phase 3: User Story 1 - exact exit codes (P1)

- [X] T003 [US1] Register cli.r6_exit_codes_exact in tests/cli/CMakeLists.txt running tests/r6/end_user_paths/exit_codes.cmake (exit code checked, no pass pattern)
- [X] T004 [US1] Write tests/r6/end_user_paths/exit_codes.cmake: the nine cases (name, command, code, message) through expect_exit.cmake in child cmake processes, then one planted case (observed code substituted by 1) that must fail; prints `r6_exit_codes_exact: OK cases=9 planted=1`
- [X] T005 [US1] Convert cli.bad_preset, cli.missing_file, cli.generate_strategy_unknown_id, cli.generate_strategy_unknown_role, cli.generate_strategy_malformed, cli.campaign_resume_missing in tests/cli/CMakeLists.txt; cli.usage_exit_code in tests/playback/CMakeLists.txt; cli.midi_export_usage and cli.midi_export_missing_input in tests/generators/CMakeLists.txt to expect_exit.cmake (same names, no WILL_FAIL)

## Phase 4: User Story 2 - approval tests fail instead of skipping (P1)

- [X] T006 [P] [US2] Replace the QSKIPs at tests/gui/test_session_workspace.cpp (3), tests/gui/test_composer_session.cpp (1) and tests/gui/test_document_workspace.cpp (1) with `QVERIFY2(row >= 0, "fixture staged no change")`

## Phase 5: User Story 3 - honesty check (P1)

- [X] T007 [US3] Register governance.r6_test_honesty in tests/governance/CMakeLists.txt running tests/r6/end_user_paths/test_honesty.cmake with the ctest command, build dir, configuration and mg_repo_check (exit code checked, no pass pattern)
- [X] T008 [US3] Write tools/repo_check/checks/test_honesty.cpp (`mg_repo_check test-honesty --ctest-json FILE [--reasons FILE]`): selects tests with PASS_REGULAR_EXPRESSION; program key = script after `-P` for cmake, first non-option argument for python, else the executable file name (case-insensitive); entries match by `match` (full test-name regex, tried first) or `programs`; defects for an unmatched test, a test matched by two name patterns, a program in two entries, an entry matching no test, an empty reason, a duplicate id; prints `test honesty: OK tests=N reasons=R`; self-test with planted cases
- [X] T009 [US3] Write tests/r6/end_user_paths/honesty-reasons.json (schema mg.test_honesty/1) with one reviewed reason per program group of the configured suite
- [X] T010 [US3] Write tests/r6/end_user_paths/test_honesty.cmake: runs `ctest --show-only=json-v1 -C <config>` in the build dir to a file, runs the check, then runs it on a planted copy with an added unlisted pass-pattern test and requires exit 1 naming it; prints `r6_test_honesty: OK planted=1`

## Phase 6: User Story 4 - end-user failure paths (P2)

- [X] T011 [US4] Register gui.r6_end_user_failure_paths (mg_studio_tests test_r6_end_user_failure_paths, offscreen, TIMEOUT 300, RUN_SERIAL) in tests/qt/CMakeLists.txt and cli.r6_end_user_failure_paths (cmake -P end_user_cli.cmake with midigenesis and midigenesis_ws) in tests/cli/CMakeLists.txt
- [X] T012 [US4] Write tests/r6/end_user_paths/test_end_user_failure_paths.cpp: approveThenUndoInWindow (W7-20) and aiVaryFromWindowPreviewsOnly (W7-44); env MG_R6_PLANT=no_undo / no_dialog withholds the step
- [X] T013 [US4] Write tests/r6/end_user_paths/end_user_cli.cmake: validate each edge file (named warning, exit 0), ws import of sysex.mid (warning), ws info and history on an empty folder (exit 3, ws.cli.not_workspace, folder empty, create exits 0); `-DPLANT=<case>` changes one expectation

## Phase 7: Polish

- [X] T014 Build through the build token; `ctest -N` count of the four named tests is 4; run them and the nine converted tests; log to .autonomy/evidence/MG-835/named-tests.log
- [X] T015 Run every planted defect once (exit-code plant, each GUI plant, each CLI plant, honesty plant, one restored QSKIP) and record them in .autonomy/evidence/MG-835/planted-defects.md with the QSKIP search result (SC-004)
- [X] T016 Run `ctest -R "^(governance|docs)\."` (governance-docs.log) and the repo-check helper self-tests; record evidence.md

## Dependencies

T001-T002 first; US1 (T003-T005) needs T002; US2 and US3 are independent; US4 needs T001. Polish last.

## Converge (2026-12-06)

Assessed spec FR-001..FR-006, SC-001..SC-004 and US1-US4 against the tree: all covered (T001-T016); no remaining
work appended. Out of scope and reported: RP-178 F8-01 and F3-09, the midi-export missing-file code (4 vs the documented 3).
