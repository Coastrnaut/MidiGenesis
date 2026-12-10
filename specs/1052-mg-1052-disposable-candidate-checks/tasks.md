# Tasks: Disposable candidate checks (MG-1052)

**Input**: specs/1052-mg-1052-disposable-candidate-checks/ (plan, spec, research, data-model,
contracts/candidate-checks.md, quickstart)

**Tests**: test-first; builds and ctest only through the token wrappers (below-normal, -j 8, --timeout 900).

## Phase 1: Setup

- [X] T001 Register `governance.r8_candidate_checks_selftest` (`candidate-checks --self-test`, PASS `candidate-checks self-test: OK`), `governance.r8_candidate_checks_data` (`candidate-checks --validate-data`, PASS `candidate-checks data: OK`) and `governance.r8_disposable_candidate` (cmake -P tests/governance/r8/disposable_candidate.cmake with REPO_CHECK, SOURCE, WORK, GIT, GENERATOR, MAKE_PROGRAM; pass on exit code, SKIP `SKIPPED:`, TIMEOUT 600, LABELS governance) in tests/repo_check/batches/r8-g11.cmake; add `candidate-checks` to tests/repo_check/parity/r8-g11.json
- [X] T002 Write the planted fixture tests/governance/r8/disposable_candidate.cmake (planted git project, LANGUAGES NONE, commits clean / docs read / Python needed; source unchanged around every run) and record the three tests failing before the driver and subcommand exist

## Phase 2: Foundational

- [X] T003 Add tracked data files tools/release/critical_mutations.tsv (`# schema mg.critical_mutation_groups/1`, header `group	note`), tools/release/performance_targets.tsv (`# schema mg.performance_targets/1`, header `kind	step	target_seconds	note`) and tools/release/retired_tests.tsv (`# schema mg.retired_tests/1`, header `name	reason`), header only
- [X] T004 Add kinds candidate_run (area native_kit), mutation_map (area tests_build) and performance (area speed_readability), recorder engineering, to tools/release/checklist.json
- [X] T005 Implement the data-file loaders ("unique group ids", "unique (kind, step); target a positive number", "reason required"; errors name file and line) and `--validate-data` in tools/repo_check/checks/candidate_checks.cpp with self-test cases

## Phase 3: User Story 1 - disposable candidate (P1)

- [X] T006 [US1] Implement `candidate-checks trace` (rules: blocker if docs not removed, Python not hidden or a step failed; not_run if a step did not run; skipped tests counted and listed only) with self-test cases (including an out-file rewrite case) in tools/repo_check/checks/candidate_checks.cpp
- [X] T007 [US1] Write cmake/disposable_candidate.cmake: refuse WORK inside SOURCE, resolve COMMIT, fresh clone with checkout --detach, remove docs/ and EXTRA_REMOVE, filtered PATH and disabled Python packages, configure/build/test under `cmake -E env`, JUnit counts, trace.tsv, status from the subcommand, HEAD-only bind through cmake/release_candidate.cmake
- [X] T008 [US1] Fixture cases: clean commit technical_pass; docs-read commit blocker (test step); Python-needed commit blocker (configure step); bind on HEAD writes native_kit/candidate_run; non-HEAD not bound; WORK inside SOURCE refused; source unchanged

## Phase 4: User Story 2 - critical mutation groups (P1)

- [X] T009 [US2] Implement `candidate-checks mutation` (missing group blocker, not covered blocker "critical regression", empty list not_run) reading `# schema mg.coverage_mutation/1`, with self-test cases

## Phase 5: User Story 3 - performance and lost checks (P2)

- [X] T010 [US3] Implement `candidate-checks performance` (summary rows of side all/candidate, largest median per kind/step; met, miss listed, unmeasured not_run; empty targets not_run; lost check blocker unless retired; no listings not_run) with self-test cases

## Phase 6: Polish

- [X] T011 Build mg_repo_check and run `^governance\.r8_`, `^governance\.(r6_test_honesty|r6_repo_check_batch_parity)$` and `^(governance|docs)\.` through the test token; record results
- [X] T012 Tick tasks; update quickstart if commands changed

## Dependencies

T001-T002 -> T003-T005 -> US1 (T006-T008) -> US2 (T009) -> US3 (T010) -> T011-T012. T003 and T004 are data files
([P] with each other); all C++ tasks share one file.

## Results (2026-12-09)

- `^governance\.r8_` (33 tests, group G11 plus neighbours): all passed, including governance.r8_candidate_checks_selftest
  (24 cases), _data, governance.r8_disposable_candidate (planted repo: clean pass, docs-read and Python-need blockers,
  HEAD bind, refusals) and governance.r8_release_candidate. r6_test_honesty and r6_repo_check_batch_parity passed.
- `^(governance|docs)\.` targeted run (test token, -j 4, --timeout 900): 371/382 finished at 23:34 EST with no new
  failure from this branch. Known failures: r6_ledger_lint, r6_spec_frozen_at_gate, round6_migration, temp_leak, and
  the pre-existing r6_evidence_build_record. governance.r7_tests_no_holdout_names and governance.build_token hit their
  own 120 s timeout under load (no file of either is touched here). r6_journal_kill_points shard 1 raised the known
  0xC0000142 popup under load and then passed (1151 s); shards 2 and 4 passed.
- quickstart.md commands are unchanged.
