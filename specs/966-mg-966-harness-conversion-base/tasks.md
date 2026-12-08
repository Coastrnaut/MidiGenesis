# Tasks: Harness conversion base (MG-966)

**Input**: Design documents from `specs/966-mg-966-harness-conversion-base/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Predecessors**: MG-905, MG-907 and M1 (MG-930..MG-934) gate only the pass record (T025). No task below calls their
code; every task T001-T024 can start before M1 lands (lead decision, reversible).

**Build rules**: build slot only, Release Ninja preset through the build token, `-j 8` below normal; no Debug and no
core presets (B6). Commit after every phase.

## Phase 1: Setup

- [X] T001 `git merge main` and commit at once; confirm tests/harness/ does not exist and no test registers through `mg_r7_converted_test` yet
- [X] T002 Create tests/harness/harness.cmake (empty skeleton with a header comment pointing to the conversion guide specs/966-mg-966-harness-conversion-base/quickstart.md) and add `include("${CMAKE_CURRENT_SOURCE_DIR}/harness/harness.cmake")` to tests/CMakeLists.txt after the runner helper include and before the first per-area include

## Phase 2: Foundational (blocks every story)

- [X] T003 Define the static library `mg_test_harness` in tests/harness/harness.cmake (sources below, include dir tests/harness, links nothing, mg_apply_flags) and the function `mg_r7_converted_test()` per contracts/registration.md: exactly one of PROGRAM+RUNNER+SOURCES or SCRIPT; ALLOW_INCLUDES and ALLOW_LINKS keywords required; C++ form calls mg_test_program, `target_link_libraries(<PROGRAM> PRIVATE mg_test_harness <ALLOW_LINKS>)`, mg_apply_flags; appends to global property MG_R7_CONVERTED_TESTS; never calls add_test
- [X] T004 [P] Implement tests/harness/report.h (`mgh::Report`: check, equal, finish printing `FAIL <id>: <message>` lines and `<name>: OK checks=<n>` only on zero failures; returns 0/1)
- [X] T005 [P] Implement tests/harness/files.h/.cpp (PlantedFolder refusing absolute and `..` names; readBytes/writeBytes; test-only FIPS 180-4 sha256Hex/sha256File)
- [X] T006 [P] Implement tests/harness/json_canon.h/.cpp (test-only reader keeping number spelling, canonical writer with sorted keys and no whitespace, firstDifference returning a JSON pointer and both values; JsonError with offset)
- [X] T007 [P] Implement tests/harness/subprocess.h/.cpp (RunSpec/RunResult per contracts/helpers.md; Win32 CreateProcessW with MSVC argv quoting, two pipe reader threads, job object kill on timeout; POSIX posix_spawn + poll; start failure 0xC0000142/0xC000012D with empty output retried, at most 3 starts; plus the interactive `Session`
  per contracts/helpers.md: open stdin kept open, readLine with timeout, closeStdin, wait with timeout, kill in the
  destructor)

## Phase 3: User Story 4 - product-free helpers that never pass silently (P2, foundation for the others' self-tests)

**Independent test**: `core.r7_harness_helpers` passes, and its planted failed check suppresses the OK line.

- [X] T008 [US4] Add tests/harness/selftest/harness_child.cpp (program `r7_harness_child` on mg_core_tests: `echo-lines` mode answering each stdin line until EOF, echo args, print env value, write to stderr, exit with given code, sleep for timeout case, run a Report with one failing check in `planted-fail` mode)
- [X] T009 [US4] Add tests/harness/selftest/harness_selftest.cpp (program `r7_harness_selftest`): exact exit/stdout/stderr capture, env entry, timeout reported, an interactive Session with the child in `echo-lines`
  mode (two request/reply round trips with stdin open, then closeStdin and exit 0; a readLine timeout reported; the
  destructor stops a child left running), start failure on a missing program, sha256 of "" and "abc" equal to the NIST vectors, canonical JSON equality under key order and whitespace, first difference on changed value, changed number spelling and missing key, and the `planted-fail` child run asserting non-zero exit and no `: OK` line; ends with `r7_harness_helpers: OK`
- [X] T010 [US4] Register both programs through `mg_r7_converted_test` (empty subject, ALLOW_LINKS empty) and `add_test(NAME core.r7_harness_helpers COMMAND mg_core_tests r7_harness_selftest $<TARGET_FILE:mg_core_tests>)` with PASS_REGULAR_EXPRESSION `r7_harness_helpers: OK`, LABELS core, TIMEOUT 120 in tests/harness/harness.cmake

## Phase 4: User Story 1 - oracle allow-list (P1)

**Independent test**: `governance.r7_test_oracle_allowlist` passes on the tree and reports all four plantings.

- [X] T011 [P] [US1] Add planted inputs under tests/harness/planted/allowlist/: subject_header (source includes its SUBJECT_HEADERS entry), unlisted_link (target_link_libraries of a product library not on ALLOW_LINKS), helper_indirect (local helper header includes the subject header), missing_lists (registration without ALLOW_INCLUDES/ALLOW_LINKS); each with its own .cmake registration text
- [X] T012 [US1] Implement tests/governance/r7/test_oracle_allowlist.cmake (cmake -P, -DROOT -DWORK): parse every `mg_r7_converted_test(` call in tests/**/*.cmake and tests/**/CMakeLists.txt except tests/harness/planted/; resolve quoted includes in the test folder and tests/harness/; fixed rule: angle-bracket std/OS headers, tests/harness/*.h, tests/support/mg_test_main.h and mg_temp_dir.h; refuse subject headers even if listed; refuse `mg::` names and `namespace mg` blocks unless a header of that area is listed; collect `target_link_libraries(<PROGRAM> ...)` anywhere under tests/ and refuse libraries not on ALLOW_LINKS or in SUBJECT_LIBS; check tests/harness/ (excluding tests/harness/planted/) and the two support headers include no product header; then run the four plantings and require each reported; print `r7_test_oracle_allowlist: OK tests=<n>` only when all hold
- [X] T013 [US1] Register `governance.r7_test_oracle_allowlist` in tests/harness/harness.cmake: `${CMAKE_COMMAND} -DROOT=${PROJECT_SOURCE_DIR} -DWORK=<bin>/r7_test_oracle_allowlist -P ...`, PASS_REGULAR_EXPRESSION `r7_test_oracle_allowlist: OK`, LABELS governance, TIMEOUT 120; add `test_oracle_allowlist.cmake` to the `cmake-scripts` entry of tests/r6/end_user_paths/honesty-reasons.json (pass-pattern test, `governance.r6_test_honesty`)

## Phase 5: User Story 3 - no holdout names (P1)

**Independent test**: `governance.r7_tests_no_holdout_names` passes and reports both run-time plantings.

- [X] T014 [US3] Implement tests/governance/r7/tests_no_holdout_names.cmake: build the two folder-name patterns from string pieces; scan the SOURCES/SCRIPT/FIXTURES of every registration, the CMake file containing it and tests/harness/ (never anything under out/); write two planted files to WORK at run time (one per name) and require both reported; print `r7_tests_no_holdout_names: OK files=<n>`
- [X] T015 [US3] Register `governance.r7_tests_no_holdout_names` in tests/harness/harness.cmake (LABELS governance, TIMEOUT 120, PASS_REGULAR_EXPRESSION on the OK line); add `tests_no_holdout_names.cmake` to the `cmake-scripts` entry of tests/r6/end_user_paths/honesty-reasons.json (pass-pattern test, `governance.r6_test_honesty`)

## Phase 6: User Story 2 - mutation driver, assertion map and property comparison (P1)

**Independent test**: `governance.r7_harness_mutation_driver` passes and reports the five planted defects.

- [X] T016 [US2] Implement tests/harness/mutation_driver.cmake mode `run` per contracts/mutation-driver.md: case line format `<id>|<baseline|mutation>|<old cmd>|<old cond>|<new cmd>|<new cond>`; token substitution @PYTHON@ @CORE_TESTS@ @QT_TESTS@ @STUDIO_TESTS@ @SRC@ @BIN@ @WORK@; verdict as CTest (exit0, pass=, fail=, willfail); log `case <id> kind=<k> old=<v> new=<v> agree=<yes|no>`; `not_run` when a side cannot start; final `mutation run: OK cases=<n>` only when every baseline is pass/pass and every mutation fail/fail
- [X] T017 [US2] Add mode `map-lint` (header `old: <path> assertions: <n> new: <path>` and a `guard: old=<cond> new=<cond>` line; rows >= n; old line unique; each new id present exactly once as a string literal in NEW_SOURCE; every group named; with CASES given, at least one `<group>-inv-<n>` case per group)
- [X] T018 [US2] Add modes `props-snapshot` (`ctest --show-only=json-v1` on BUILD_DIR filtered by REGEX to the FR-008 properties; build/source dirs replaced by tokens; command excluded; sorted `<test>\t<property>\t<value>` lines) and `props-compare` (`DIFF`/`MISSING` lines; names in ADDED allowed only in AFTER; `properties: OK tests=<n>`)
- [X] T019 [P] [US2] Add planted inputs under tests/harness/planted/mutation/: stand-in old/new commands (`cmake -E` and small cmake -P scripts), agree.cases (baseline pass/pass, two mutations fail/fail), mismatch.cases (new passes, old fails), map_missing_row.md, map_unknown_id.md with a tiny new source, snap_before.txt / snap_changed.txt (one RUN_SERIAL change) / snap_missing.txt (one name removed)
- [X] T020 [US2] Implement tests/governance/r7/harness_mutation_driver_test.cmake running every mode on the plantings (agree OK; mismatch detected without OK; both map defects detected; both property defects detected; equal snapshots OK) and printing `r7_harness_mutation_driver: OK`; register `governance.r7_harness_mutation_driver` in tests/harness/harness.cmake (LABELS governance, TIMEOUT 120, PASS_REGULAR_EXPRESSION on the OK line); add `harness_mutation_driver_test.cmake` to the `cmake-scripts` entry of tests/r6/end_user_paths/honesty-reasons.json (pass-pattern test, `governance.r6_test_honesty`)

## Phase 7: Polish and verification

- [X] T021 Reconfigure the slot (`cmake --preset windows-msvc-ninja` through msvc_env), build Release through the build token, run `ctest --preset agent-ninja-release -R "^(governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r7_harness_mutation_driver|core\.r7_harness_helpers)$"`. Outcome: targeted tests under cycle-time rule 2 (owner 2026-12-07) in place of the full Release run: own 75/75, governance/docs 326/333 then the 7 load failures 7/7 on rerun, touched areas 890/891 then core.r7_stats_validate 1/1 on rerun.
- [X] T022 Take `props-snapshot` of the whole test list on main's build and on the branch build and run `props-compare` with ADDED = the four new tests (SC-005); commit both snapshots under specs/966-mg-966-harness-conversion-base/evidence/
- [X] T023 Update quickstart.md and contracts/ where the implemented commands, outputs or file names differ (before the gate only); confirm mg_test_harness reaches the runner link (plan item 1)
- [X] T024 Confirm `governance.qt_free_core`, `governance.r6_no_python_tooling`, `governance.r6_test_honesty` and the `^(governance|docs)\.` set pass; full Release ctest after the final `git merge main` (group-level, shared with MG-967..969). Outcome: targeted tests under cycle-time rule 2 (owner 2026-12-07) in place of the full Release run: own 75/75, governance/docs 326/333 then the 7 load failures 7/7 on rerun, touched areas 890/891 then core.r7_stats_validate 1/1 on rerun.
- [X] T025 Pass record (lead): gate after MG-905, MG-907 and MG-930..MG-934 are recorded; this is the only step that waits on predecessors

## Dependencies

- T001-T002 → T003-T007 → US4 (T008-T010) → US1, US3, US2 in any order (US1 T011 [P] with US2 T019 [P]).
- MG-967..MG-969 need T003 (helper), T004-T007 (helpers) and T016-T018 (driver); they can start their own spec work at once.

## Parallel examples

- T004, T005, T006, T007 are separate files.
- T011 and T019 (planted inputs) in parallel; T014 independent of US1/US2 files.

## Implementation strategy

MVP is Phase 2 + US4 + US1 (the allow-list is the gate other groups need first); then US3 and US2. All in one group
branch with MG-967..969; one full Release ctest for the group.
