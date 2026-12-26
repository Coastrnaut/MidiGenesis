# Tasks: File and function size report, no quota (MG-1167)

**Input**: specs/1167-mg-1167-file-and-function-size-report-no-quota/ (spec.md, plan.md, research.md R1-R5, data-model.md, contracts/size-report.md, quickstart.md)

**Tests**: requested (FR-008, SC-001..SC-004): `governance.size_report` and `governance.size_report_fixtures` with expected report files.

**Start condition**: builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. The report never edits any file other than its own outputs.

## Phase 1: Setup

- [X] T001 Add `size-report` to tests/governance/r8/repo_check_subcommands.txt and tools/repo_check/checks/size_report.cpp to the tool's source list (2026-12-24: the list is now tests/governance/repo_structure/repo_check_subcommands.txt; the source list is a glob; governance.r8_repo_check_subcommands passed, group-logs/g9/test-2.log)
- [X] T002 [P] Create tests/governance/size_report/fixtures/ with four trees and an expected report each: 81-line function; known per-area totals; shrunk function plus a previous report; 10,000-line function (FR-008) (2026-12-24: per amendment 001 the four trees and their expected reports are in the self-test of tools/repo_check/checks/size_report.cpp; size-report self-test: OK (14 cases), group-logs/g9/selftest-size-report.log)

## Phase 2: Foundational

- [X] T003 Implement file walking in tools/repo_check/checks/size_report.cpp: tracked files only, four areas (product src/ include/, tooling tools/, tests tests/, build cmake/ and CMakeLists.txt), MG-1006 exclusions plus `fixtures/` and `planted/` listed with their rule, unreadable files listed as skipped (FR-001, FR-006, FR-013) (2026-12-24: case known-totals-report passed, selftest-size-report.log; the exclusion rules are the report's own list (fixtures/, planted/, generated/, third-party), named in each report, not MG-1006's table)
- [X] T004 Implement line counting: physical and code lines (not blank, not comment-only) (FR-011) (2026-12-24: cases planted-81-report and known-totals-report passed, selftest-size-report.log)

## Phase 3: User Story 1 - See the longest files and functions (P1)

**Independent test**: fixture reports equal their expected files; 81-line function listed with 81.

- [X] T005 [US1] Implement the C++ function scanner (skip comments, string, character and raw-string literals; name line to closing brace inclusive; lambdas and macro bodies in the enclosing function) and CMake `function`/`macro` blocks; list known limits (FR-012) (2026-12-24: the known-totals tree plants comments, strings, a raw string, a char literal, a digit separator, an initializer list, a lambda and CMake blocks; passed, selftest-size-report.log; the scanner notes are under "How it counts")
- [X] T006 [US1] Write the report: `commit` line from `--commit` (default `unknown`), totals, 20 longest files and functions ranked by lines then path then name, pinned marks from registration paths, `*frozen.json`, excluded and skipped lists; output to `<build>/reports/size-report.md`; no date (FR-002, FR-007, FR-009, FR-010) (2026-12-24: governance.size_report passed in 15.2 s, test-2.log; the pinned mark is planted in known-totals-report)
- [X] T007 [US1] Register `governance.size_report` (real tree) and `governance.size_report_fixtures` (byte compare with expected files) in tests/governance/size_report/size_report.cmake (2026-12-24: registered in tests/repo_check/batches/mg-1167.cmake and in the gate list; both passed, test-2.log)

## Phase 4: User Story 2 - See the change since the last report (P2)

**Independent test**: shrunk-function fixture shows -20; missing previous shows "first report".

- [X] T008 [US2] Parse the previous report (plain line steps), compare by path and by path plus name, write per-area deltas, entered/left and length changes; missing or unreadable previous gives "first report" with a note (FR-003) (2026-12-24: cases change-report, write-refreshes-last, reread-no-change and bad-last-first-report passed, selftest-size-report.log)

## Phase 5: User Story 3 - No quota, ever (P1)

**Independent test**: 10,000-line fixture passes; no forbidden word in any report.

- [X] T009 [US3] Exit 0 whenever written, 2 when unwritable or bad option, never 1; fixture test asserts none of "quota", "limit", "threshold", "too long", "exceeds", "maximum" appears (FR-004, FR-005) (2026-12-24: cases ten-thousand-passes, no-quota-words, bad-option-2 and unwritable-2 passed, selftest-size-report.log; the real report has none of the words either)

## Phase 6: Polish

- [X] T010 Run `mg_repo_check size-report --write --commit <sha>` once to create docs/lab/engineering/reports/size-report.md (FR-010) and run twice on the same tree to confirm identical bytes (SC-003); record the run time (under 30 s) in specs/1167-mg-1167-file-and-function-size-report-no-quota/evidence.md (2026-12-24: per amendment 001 the copy is tools/repo_check/data/size-report.tsv, b6322dd940; 11.8 s on 6,781 files; two runs gave identical bytes; group-logs/g9/size-report-write.log and size-report-run2.log; the time is recorded in converge.md, since logs and notes stay out of the spec folder)
- [X] T011 Targeted tests through the test pool: `governance.size_report`, `governance.size_report_fixtures`, the governance-docs group and the repo_check suites (2026-12-24, C:/GIT/MidiGenesis-tmp/group-logs/g9/test-3.log: 225 tests, size_report, size_report_fixtures and the repo_check suites Passed, only governance.r6_test_honesty red; that one Passed in gate 4c, run 20261225T034316Z, and the whole set in windows-ci run 51726190600 on main 462811aa3e)

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T007) -> US2 (T008) and US3 (T009) -> Polish.

## Parallel examples

- T002 beside T001; T008 and T009 touch different parts of the same file, so one at a time.

## Implementation strategy

MVP is US1 with the fixture comparisons; US2 adds the change section; US3 is a small exit-code and wording guard.

## Phase 7: Convergence

- [X] T012 Record in an amendment that the exclusion rules are the report's own named list (fixtures/, planted/, generated/, third-party, holdout names left out and only counted) and not MG-1006's table, or read MG-1006's rules, per FR-006 and the spec's MG-1006 assumption (partial) (2026-12-24: amendments/002.md)
