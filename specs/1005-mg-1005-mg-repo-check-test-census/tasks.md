# Tasks: Test census from the CTest json-v1 listing (MG-1005)

**Input**: Design documents from `specs/1005-mg-1005-mg-repo-check-test-census/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/test-census-cli.md, quickstart.md

**Tests**: requested (constitution V, FR-015): planted self-test cases are written before the run logic in each story.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Add `helpers/ctest_json.cpp` to the mg_repo_check sources in tools/repo_check/CMakeLists.txt (S1, one line)

## Phase 2: Foundational (shared listing reader)

- [X] T002 Declare the shared listing API in tools/repo_check/repo_check.h: `optionValue`/`optionValues` (repeatable option; not named argValue because six checks keep a local argValue and two of them take a Context, which argument-dependent lookup would make ambiguous),
  CTest listing types (test name, config, command or none, backtrace chain, properties by name), `readCtestListing`
  (exit-2 on not `kind == "ctestInfo"` or no `tests` array), `ctestProgramKey` (research R3 incl. runner hosts)
- [X] T003 Implement them in tools/repo_check/helpers/ctest_json.cpp (backtrace chain walks `nodes[i].parent`, each
  node with `line` gives `file:line`, innermost first; out-of-range index gives no chain and a flag)
- [X] T004 Add helper self-test cases for the reader (chain, missing command, bad kind, program keys incl.
  `mg_core_tests <program>`) to helperSelfTest in tools/repo_check/helpers/selftest.cpp

## Phase 3: User Story 1 - One census row per test and configuration (P1) MVP

**Goal**: rows, summary and determinism. **Independent test**: planted listings with known counts.

- [X] T005 [US1] Planted self-test cases in tools/repo_check/checks/test_census.cpp: rows == tests per config,
  config-only test listed under `only-in`, missing command shows `unresolved` and is counted, two runs byte-identical,
  placeholders `<src>`/`<build>`/`<home>` (FR-017; longest matching prefix first, so a build root inside the source
  root becomes `<build>`), timing kinds `single-run`, `running-average`, `unknown`,
  `not-given`, bad listing exit 2, missing `--revision` exit 2, bad `--list` exit 2
- [X] T006 [US1] Implement argument parsing (`--revision`, `--list CONFIG=PLATFORM=FILE`, `--out`, `--timing
  CONFIG=FILE`, `--source-root`, `--build-root`) and row building with the column order of data-model.md
  ("columns in order ... revision, config, platform, name, registration, command, ...reviewer_2, reason") in
  tools/repo_check/checks/test_census.cpp
- [X] T007 [US1] Implement timing readers (CTestCostData.txt `<name> <runs> <avg>` until `---`; LastTest.log
  `N/M Test: <name>` then `Test time = <s> sec`; other format exit 2) in tools/repo_check/checks/test_census.cpp
- [X] T008 [US1] Implement files named (FR-003), Python use (FR-006), other_properties, escaping (`\t`, `\n`, `\`) and
  the summary (FR-008 digest of sorted `config<TAB>name` keys) plus sorted output (FR-016) in test_census.cpp

## Phase 4: User Story 2 - Registrations, cases and assertions apart (P1)

- [X] T009 [US2] Planted cases: family of 4 with `cases=unknown assertions=unknown`, reviewed numbers carried with
  `cases-reviewed=1`, duplicate name defect (exit 1, outputs still written), duplicate label defect
- [X] T010 [US2] Implement families, cases/assertions summary and duplicate name/label defects in test_census.cpp

## Phase 5: User Story 3 - Re-review keeps sign-off honest (P2)

- [X] T011 [US3] Planted cases: changed fingerprint clears review columns and marks `changed`; unchanged carries;
  added/removed; renamed-candidate; `not-compared` config; disposition without reviewer 1; changed/critical/uncertain
  with disposition but no reviewer 2; unknown previous header exit 2; the tool never writes a reviewer
- [X] T012 [US3] Implement previous-census reader (header must equal schema columns), fingerprint (research R5),
  carry-over and needs-review markings (FR-010, FR-011) in test_census.cpp

## Phase 6: User Story 4 - Restricted paths (P2)

- [X] T013 [US4] Planted cases: unreferenced registration file listed; `out/r6-holdout` and `R6-HOLDOUT-copy`
  excluded by name with nothing below in any output; directory symlink/junction not followed (case skipped with a
  recorded note when the host cannot create links); root `../x` and absolute outside root exit 2; root that is a link
  not followed; inaccessible directory recorded (simulated through the walker's error path: the walker takes a
  directory-open function so the self-test can inject a failure without changing permissions on the host)
- [X] T014 [US4] Implement the bounded walker and scope log (FR-012, FR-013) in test_census.cpp

## Phase 7: User Story 5 - Shared reader in the existing checks (P3)

- [X] T015 [P] [US5] Switch tools/repo_check/checks/windows_only_labels.cpp to `optionValue` and the shared listing
  reader; self-test cases unchanged
- [X] T016 [P] [US5] Switch tools/repo_check/checks/test_honesty.cpp to `optionValue` and `ctestProgramKey`
  (host-plus-argument keys disabled for its rule so its verdicts stay identical); self-test unchanged

## Phase 8: Polish and registration

- [X] T017 Write tests/governance/r8/test_census.cmake: `ctest --show-only=json-v1` of the build (no test run),
  census twice into the build tree, rows == listing tests, byte-identical, `test census: OK`
- [X] T018 Register `governance.r8_test_census_selftest` and `governance.r8_test_census` in
  tests/repo_check/batches/r8-g2.cmake and add tests/repo_check/parity/r8-g2.json (new check, replaces no file)
- [ ] T019 Configure, build and run targeted tests through the token wrappers: the two new tests,
  `^(governance|docs)\.`, `governance.r6_repo_check_helpers`, `governance.r6_repo_check_batch_parity`,
  `governance.r7_windows_only_labels`, `governance.r6_test_honesty`; record results in the feature report

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 (US4 independent of US2/US3 but shares the file); US5 after
Foundational (parallel to US1..US4, different files). Polish last.

## Parallel examples

T015 and T016 run in parallel with T005..T014 (different files).

## Implementation strategy

MVP = Foundational + US1 (rows and summary). Then US2, US3, US4 in one file, US5, registration and targeted tests.
