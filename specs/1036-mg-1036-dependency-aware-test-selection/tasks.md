# Tasks: Dependency-aware test selection with full fallback (MG-1036)

**Input**: specs/1036-mg-1036-dependency-aware-test-selection/ (plan.md, spec.md, research.md, data-model.md,
contracts/test-select.md, quickstart.md)

**Tests**: test-first (constitution V): both checks are registered and fail before the subcommand and driver exist.
Every build and ctest run goes through the token wrappers from the slot root (`cmake/msvc_env.cmake` +
`cmake/build_token.cmake`, `-DPOOL=test` for ctest), below-normal, `-j 8`, `--timeout 900`.

## Phase 1: Setup

- [X] T001 Create the group batch file tests/repo_check/batches/r8-g11.cmake registering `governance.r8_test_select_selftest` (`mg_add_repo_check ... CHECK test-select ARGS --self-test`, PASS `test-select self-test: OK`) and `governance.r8_test_select_fixture` (cmake -P tests/governance/r8/test_select.cmake with REPO_CHECK, SOURCE, WORK, GIT, CTEST, BUILD_DIR, CONFIG; SKIP_REGULAR_EXPRESSION `SKIPPED:`, PASS `test_select_fixture: OK`, TIMEOUT 600, LABELS governance)
- [X] T002 Write tests/governance/r8/test_select.cmake skeleton that requires REPO_CHECK/SOURCE/WORK, prints `SKIPPED: git not found` without git, and fails (`test_select_fixture: FAIL ...`) while cmake/test_select.cmake is missing; configure and run both tests through the tokens and record that both fail (test-first)

## Phase 2: Foundational

- [X] T003 Implement map loading, glob matching (`*`, `**`, `?`, ASCII case-insensitive; selector `test:<regex>` | `label:<regex>` | `full`; header `pattern	selector	note`; malformed line -> exit 2 with `<file>:<line>`) in tools/repo_check/checks/test_select.cpp
- [X] T004 Implement listing read (readCtestListing), per-test labels and declared inputs (command args, ENVIRONMENT values after `=` split on `;`, WORKING_DIRECTORY; only paths strictly below --source-root) and the changes file reader (`<kind>\t<path>`, kinds A M D R-old R-new U) in tools/repo_check/checks/test_select.cpp

## Phase 3: User Story 1 - leaf change selects covering tests (P1)

**Independent test**: self-test cases map-row and declared-input selection; fixture AC01 leaf mutant vs full run.

- [X] T005 [US1] Implement selection (union of map-row tests and declared-input tests per path), the record DIR/selection.txt (`test-select v1`, verdict, change, reason, select lines) and DIR/selected.txt, deleting both first, final line `test-select: OK verdict=<v> selected=<n> changes=<n>` in tools/repo_check/checks/test_select.cpp
- [X] T006 [US1] Self-test cases: map row selects area test, declared input selects an unmapped-but-named test, union of rows, case-insensitive match, `**` and `*` semantics in tools/repo_check/checks/test_select.cpp
- [X] T007 [US1] Write the driver cmake/test_select.cmake (remove previous outputs; changed paths from `git diff --name-status -M <base>`, `git diff --cached --name-status -M`, `git ls-files --others --exclude-standard`; base default merge-base with round8/integ else HEAD~1; `ctest --show-only=json-v1` listing; test-select; ctest -R on the selected names and `-L ^tier_fast$` when SMOKE, or `-L ^tier_gate$` on full-gate, each with `--output-junit`; verify; refusals `test_select: REFUSED <why>`)
- [X] T008 [US1] Add the real map cmake/test_selection_map.tsv (conservative rows: leaf areas such as tests/governance/r8/**, tests/repo_check/batches/**, specs/**, docs/** to their test patterns; `full` for CMakeLists.txt, cmake/**, CMakePresets.json, include/**, src/**, tools/** shared code, the map and the driver)
- [X] T009 [US1] Fixture AC01 in tests/governance/r8/test_select.cmake: planted git repo with area_a/, area_b/, shared/, a planted LANGUAGES NONE project whose tests read the areas' files (tiers: label tier_gate/tier_fast set directly), map rows; leaf change selects only area A; mutant fails the selected run and the full run fails on the same test only (selected ⊇ full failures)

## Phase 4: User Story 2 - unknown or uncertain changes run the full gate (P1)

- [X] T010 [US2] Implement full-gate reasons `unknown path`, `mapped full`, `stale map row`, `too many changes` and the no-changes verdict in tools/repo_check/checks/test_select.cpp, with self-test cases for each plus malformed map and unreadable listing (exit 2)
- [X] T011 [US2] Fixture AC02: unmapped resource read by a test without naming it -> full-gate, failure found, executed list equals the full list; mapped-full and stale-row cases; no changes with SMOKE=OFF refuses; no repository refuses (tests/governance/r8/test_select.cmake)

## Phase 5: User Story 3 - renames, deletes and fresh evaluation (P2)

- [X] T012 [US3] Fixture AC03: rename area_a -> area_b selects both; delete in mapped area selects area; delete of unmapped path -> full-gate; rename to unmapped path -> full-gate; planted stale selection.txt/junit claiming pass is removed and not reported; omitted dependency (test reads shared/ unmapped, undeclared) -> full-gate and failure found (tests/governance/r8/test_select.cmake)
- [X] T013 [P] [US3] Self-test cases for D, R-old/R-new handling in tools/repo_check/checks/test_select.cpp

## Phase 6: User Story 4 - batch verification (P2)

- [X] T014 [US4] Implement `--verify --selection DIR --junit FILE...`: per-case `case <name> <pass|fail|not-run>`, `extra` lines, aggregate `test-select verify: <pass|fail|incomplete> selected=N passed=N failed=N not_run=N`, exit 0 only for pass (tools/repo_check/checks/test_select.cpp); confirm the CMake 4.4 JUnit statuses (research R3) on the fixture
- [X] T015 [US4] Self-test cases: all pass, one fail, one skipped, one absent (early stop), extra case; fixture AC04 through the driver with a planted skipped test (SKIP_REGULAR_EXPRESSION) -> aggregate incomplete (tests/governance/r8/test_select.cmake)

## Phase 7: Polish

- [X] T016 Real-map check (SC-005): add `--check-map` to test-select (exit 1 naming each non-`full` row that matches no test of the listing) and call it from tests/governance/r8/test_select.cmake on the real map with a fresh listing of BUILD_DIR/CONFIG (passed by T001's registration); also run the driver once with DRY_RUN=ON on the slot build and record the verdict in the commit
- [X] T017 Targeted tests through the test token: `^governance\.r8_test_select`, `^(governance|docs|build)\.`, `^governance\.r8_` (known 4 failures ignored); record results in the commit
- [X] T018 Tick tasks and update quickstart if commands changed

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T009) -> US2 (T010-T011) -> US3 (T012-T013) -> US4 (T014-T015) -> T016-T018.
US2-US4 build on the same source file, so they run in order; T013 can run beside T012.

## Implementation strategy

MVP = US1 + US2 (fail-closed selection). US3 and US4 complete the AC set. One commit per task group.

## Results (2026-12-09)

- Targeted run (`^(governance|docs|build)\.`, 388 tests, test token, -j 4): 381 passed, 7 failed. Four are the known
  failures named in the brief (r6_ledger_lint, r6_spec_frozen_at_gate, round6_migration, temp_leak);
  r6_evidence_build_record (EBR-007) fails on the base as well. Two were caused by this group and are fixed:
  governance.r6_test_honesty (the fixture had a pass pattern without a reviewed reason; it now passes on its exit code)
  and governance.r6_repo_check_batch_parity (the new checks had no parity record; tests/repo_check/parity/r8-g11.json
  added). Both re-run green with the MG-1051 run (9/9).
