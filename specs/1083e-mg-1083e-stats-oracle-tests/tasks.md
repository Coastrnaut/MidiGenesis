# Tasks: Family D slice e (stats oracle tests disposed, parity coverage recorded)

**Input**: Design documents from `specs/1083e-mg-1083e-stats-oracle-tests/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stats-oracle-coverage.md

## Phase 1: Setup

- [ ] T001 Recount the assertion sites (`check(` calls and assert statements, per line) and the `S.`/`stats.` calls of stats.py top-level defs in the eight files tests/r6/stats/test_*.py; record the counts in specs/1083e-mg-1083e-stats-oracle-tests/evidence/disposition.md

## Phase 2: User Story 1 - Per-group disposition (P1)

**Independent test**: every assertion site has one row; per-file totals equal T001's recount.

- [ ] T002 [US1] Write the per-assertion disposition (file, line, assertion, subject, route kept-T4 | retires-with-MG-1084 | converted) in specs/1083e-mg-1083e-stats-oracle-tests/evidence/disposition.md, with the rule that retained-Python subjects are never routed converted (FR-001..002)

## Phase 3: User Story 2 - Coverage record and check (P1)

**Independent test**: governance.r8_stats_oracle_coverage passes on the real tree; the self-test catches the 5 planted defects.

- [ ] T003 [P] [US2] Write tests/governance/r8/stats_oracle_coverage.tsv: header `function	tests	parity	note`, one row per called stats.py function; "tests: `;`-separated basenames ... (must equal the computed set)", "parity: a method name present in ... cases.json or `-`"
- [ ] T004 [US2] Implement tools/repo_check/checks/stats_oracle_coverage.cpp (MG_REPO_CHECK "stats-oracle-coverage"): defects coverage-unknown, coverage-stale, coverage-method, coverage-duplicate, coverage-tests; OK line `stats oracle coverage: OK (<n> functions: <c> covered, <u> not covered; every method covered: yes|no)`; exit 2 on an unreadable input; offline, no process start
- [ ] T005 [US2] Self-test in the same file: a clean planted tree passes and each of the 5 planted defects is reported (`stats-oracle-coverage self-test: OK`)
- [ ] T006 [US2] Register governance.r8_stats_oracle_coverage and governance.r8_stats_oracle_coverage_selftest in tests/repo_check/batches/r8-mg1083e.cmake

## Phase 4: User Story 3 - Kept files stay mapped (P2)

- [ ] T007 [US3] Record the outcome in the MG-1083e row's assertions column of tests/governance/r8/family_d_slices.tsv (kept under T4 until r6_stats_parity covers every method; see stats_oracle_coverage.tsv); census and map rows unchanged

## Phase 5: Polish

- [ ] T008 Build mg_repo_check and run targeted tests `^(governance|docs)\.` plus governance.r8_stats_oracle_coverage(_selftest) and governance.r8_python_census(_selftest) through the token; record results in specs/1083e-mg-1083e-stats-oracle-tests/quickstart.md

## Dependencies

T001 → T002; T001 → T003 → T004 → T005 → T006 → T008; T007 independent. US1 and US2 are independent of each other.

## Parallel example

T002 (evidence) and T003 (data) touch different files and can run together after T001.

## Implementation strategy

MVP: US2 (the coverage check) since it is the measurable gate for retiring stats.py; US1 completes the record; US3 is a one-line data edit.
