# Tasks: File and function size report, no quota (MG-1167)

**Input**: specs/1167-mg-1167-file-and-function-size-report-no-quota/ (spec.md, plan.md, research.md R1-R5, data-model.md, contracts/size-report.md, quickstart.md)

**Tests**: requested (FR-008, SC-001..SC-004): `governance.size_report` and `governance.size_report_fixtures` with expected report files.

**Start condition**: builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. The report never edits any file other than its own outputs.

## Phase 1: Setup

- [ ] T001 Add `size-report` to tests/governance/r8/repo_check_subcommands.txt and tools/repo_check/checks/size_report.cpp to the tool's source list
- [ ] T002 [P] Create tests/governance/size_report/fixtures/ with four trees and an expected report each: 81-line function; known per-area totals; shrunk function plus a previous report; 10,000-line function (FR-008)

## Phase 2: Foundational

- [ ] T003 Implement file walking in tools/repo_check/checks/size_report.cpp: tracked files only, four areas (product src/ include/, tooling tools/, tests tests/, build cmake/ and CMakeLists.txt), MG-1006 exclusions plus `fixtures/` and `planted/` listed with their rule, unreadable files listed as skipped (FR-001, FR-006, FR-013)
- [ ] T004 Implement line counting: physical and code lines (not blank, not comment-only) (FR-011)

## Phase 3: User Story 1 - See the longest files and functions (P1)

**Independent test**: fixture reports equal their expected files; 81-line function listed with 81.

- [ ] T005 [US1] Implement the C++ function scanner (skip comments, string, character and raw-string literals; name line to closing brace inclusive; lambdas and macro bodies in the enclosing function) and CMake `function`/`macro` blocks; list known limits (FR-012)
- [ ] T006 [US1] Write the report: `commit` line from `--commit` (default `unknown`), totals, 20 longest files and functions ranked by lines then path then name, pinned marks from registration paths, `*frozen.json` and schema SQL, excluded and skipped lists; output to `<build>/reports/size-report.md`; no date (FR-002, FR-007, FR-009, FR-010)
- [ ] T007 [US1] Register `governance.size_report` (real tree) and `governance.size_report_fixtures` (byte compare with expected files) in tests/governance/size_report/size_report.cmake

## Phase 4: User Story 2 - See the change since the last report (P2)

**Independent test**: shrunk-function fixture shows -20; missing previous shows "first report".

- [ ] T008 [US2] Parse the previous report (plain line steps), compare by path and by path plus name, write per-area deltas, entered/left and length changes; missing or unreadable previous gives "first report" with a note (FR-003)

## Phase 5: User Story 3 - No quota, ever (P1)

**Independent test**: 10,000-line fixture passes; no forbidden word in any report.

- [ ] T009 [US3] Exit 0 whenever written, 2 when unwritable or bad option, never 1; fixture test asserts none of "quota", "limit", "threshold", "too long", "exceeds", "maximum" appears (FR-004, FR-005)

## Phase 6: Polish

- [ ] T010 Run `mg_repo_check size-report --write --commit <sha>` once to create docs/lab/engineering/reports/size-report.md (FR-010) and run twice on the same tree to confirm identical bytes (SC-003); record the run time (under 30 s) in specs/1167-mg-1167-file-and-function-size-report-no-quota/evidence.md
- [ ] T011 Targeted tests through the test pool: `governance.size_report`, `governance.size_report_fixtures`, the governance-docs group and the repo_check suites

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T007) -> US2 (T008) and US3 (T009) -> Polish.

## Parallel examples

- T002 beside T001; T008 and T009 touch different parts of the same file, so one at a time.

## Implementation strategy

MVP is US1 with the fixture comparisons; US2 adds the change section; US3 is a small exit-code and wording guard.
