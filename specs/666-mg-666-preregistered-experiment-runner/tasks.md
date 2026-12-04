# Tasks: Preregistered experiment runner (MG-666, R6-002)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md in
`specs/666-mg-666-preregistered-experiment-runner/`
**Tests**: required (test-first). Each named test is written and run red before the implementation it guards.
Named tests (10): governance.r6_runner, governance.r6_runner_method_gate, governance.r6_runner_raw_p_only,
governance.r6_runner_wrong_build, governance.r6_runner_bin_root, governance.r6_claim_table_rules_frozen,
governance.r6_runner_refuses_changed_hash, governance.r6_runner_null_report, governance.r6_stats_parity,
core.r6_stats_parity_reference.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create folders scripts/r6/runner/, scripts/r6/stats/, tests/r6/runner/fixtures/analyses/ and the entry script skeleton scripts/r6/run_experiment.py (inserts its own directory into sys.path, calls runner.cli.main)
- [X] T002 Register the nine governance tests in tests/governance/CMakeLists.txt (inside the Python3 block; `python -I`; PASS_REGULAR_EXPRESSION "<name>: OK"; TIMEOUT 300; dev binaries passed as `--bin-dir $<TARGET_FILE_DIR:midigenesis_studio_core>` and `--core-tests $<TARGET_FILE:mg_core_tests>`) and the program `r6_stats_parity` plus core.r6_stats_parity_reference in tests/core/CMakeLists.txt (mg_core_tests runner, links mg_core only)
- [X] T003 Write the planted-root builder tests/r6/runner/plant.py (copies tests/r6/runner/fixtures/entries.md with computed Index hashes, frozen.json, validated_methods.json, claim-table rules copy, analyses as scripts/r6/eNN/analysis.py, fixture manifest copy, optional evidence-build.json from the real `--version --json` of copied binaries, bin-root with release/ copies of midigenesis.exe and midigenesis_studio_core.exe, `git init` + commit for a clean tree)
- [X] T004 [P] Write planted entries tests/r6/runner/fixtures/entries.md (E90 contrast null, E91 contrast no data, E92 contrast with unvalidated method and fallback, E93 census calling the studio CLI, E94 contrast support with a Holm-returning variant E95, E96 contrast without its analysis) and analyses in tests/r6/runner/fixtures/analyses/e90.py..e95.py, plus tests/r6/runner/fixtures/song.mgl

## Phase 2: Foundational (statistics package and parity, US8; blocks the analyses)

- [X] T005 [P] [US8] Write tests/r6/runner/fixtures/parity_vectors.json (tied, zero, all-positive, mixed and n > 300 vectors; quantile probabilities; Holm families with a not-run cell; bootstrap resamples 2000 seed 20261203) and tests/r6/runner/fixtures/published_examples.json (R wilcox.test depression example V = 40 one-sided p = 0.01953125; n = 10 exact critical values 10/8/5/3 at one-sided 0.05/0.025/0.01/0.005; Holm example 0.01, 0.04, 0.03, 0.005 -> H1 and H4 rejected; quantile7 of 1..10 -> 1, 3.25, 5.5, 7.75, 10; Newcombe 1998 Wilson intervals 81/263, 15/148, 0/20, 1/29)
- [X] T006 [US8] Write test tests/r6/runner/test_stats_parity.py (governance.r6_stats_parity: runs `mg_core_tests r6_stats_parity write`, compares with scripts/r6/stats within 1e-12, bootstrap exact; Python vs published examples; planted perturbation reported) and see it fail
- [X] T007 [US8] Write tests/r6/runner/stats_parity.cpp (`write` and `reference` modes; prints `r6_stats_parity_reference: OK`) and see core.r6_stats_parity_reference pass after a Release build
- [X] T008 [US8] Implement scripts/r6/stats/__init__.py (wilson, RandomStream, quantile7, wilcoxon_signed_rank with one-sided p, rank_biserial, bootstrap_rank_biserial, holm, bootstrap_ci, mcnemar_exact, spearman, spearman_bootstrap_ci, kendall_tau_b, mean, median) and scripts/r6/stats/README.md (differences to docs/lab/paper/exp/stats.py); governance.r6_stats_parity passes

## Phase 3: User Story 1 - frozen entries (P1)

- [X] T009 [US1] Write test tests/r6/runner/test_refuses_changed_hash.py (governance.r6_runner_refuses_changed_hash: real Index hashes equal recomputed and frozen hashes; planted one-character change refused with `not_run: freeze_mismatch`, exit 7; unknown id exit 2 with nothing written; E96 without analysis -> `not_run: analysis_missing` exit 7; freeze.py add-only refusal) and see it fail
- [X] T010 [US1] Implement scripts/r6/runner/entry.py (CRLF-normalised entry text and sha256, Index parsing, field parsing, configurations, confirmatory flag) and scripts/r6/runner/freeze.py (--write add-only, --check), write scripts/r6/runner/frozen.json for the 42 registered entries

## Phase 4: User Story 2 - manifest and logs (P1)

- [X] T011 [US2] Write test tests/r6/runner/test_runner.py (governance.r6_runner: dry run of E93 via --dev-bin from another working directory; every manifest field of data-model.md; attempts.jsonl call line with exit 0 and ok true; deviations.md "none"; result files; missing fixture manifest recorded as null; --evidence-dir receives the files plus runner-run.json with sha256 values; no output file contains the home-directory path) and see it fail
- [X] T012 [US2] Implement scripts/r6/runner/context.py (studio calls through `midigenesis_ws`/`midigenesis_studio_core` only, attempts log, exclusions, Qt PATH) and scripts/r6/runner/cli.py (argument parsing, mode, pipeline order of plan §Design, manifest with reuse key, output folders, overwrite refusal, --evidence-dir copy with runner-run.json, exit codes of contracts/runner-cli.md)

## Phase 5: User Story 3 - truthful outcomes (P1)

- [X] T013 [US3] Write test tests/r6/runner/test_null_report.py (governance.r6_runner_null_report: E90 -> outcome null with estimate, interval, p_raw, mde and "MDE at the achieved n" in result.md; E91 -> not_estimable with reason and coverage, result.md without "null"/"not distinguished"; analysis without MDE -> exit 5 and `not_run: invalid_result` naming mde) and see it fail
- [X] T014 [US3] Implement scripts/r6/runner/result.py (validation per contracts/result.md, rendering of result.md, paper consequence quote)

## Phase 6: User Story 4 - method gate (P1)

- [X] T015 [US4] Write test tests/r6/runner/test_method_gate.py (governance.r6_runner_method_gate: absent method -> `not_run: method_not_validated` naming it, exit 7, analysis not run; failed status likewise; --use-fallback with validated fallback -> runs, deviation logged; census skips the gate, recorded skipped) and see it fail
- [X] T016 [US4] Implement the method gate in scripts/r6/runner/cli.py

## Phase 7: User Story 5 - raw p only (P1)

- [X] T017 [US5] Write test tests/r6/runner/test_raw_p_only.py (governance.r6_runner_raw_p_only: E94 result holds p_raw and no holm/adjust key in primary; E95 returning holm_p rejected exit 5 naming the key; scripts/r6/runner never calls stats.holm) and see it fail
- [X] T018 [US5] Enforce the forbidden-key rule in scripts/r6/runner/result.py

## Phase 8: User Story 6 - evidence build (P1)

- [X] T019 [P] [US6] Write test tests/r6/runner/test_wrong_build.py (governance.r6_runner_wrong_build: record with another source commit -> `not_run: wrong_build` naming the field; missing record; missing CLI; missing configuration) and see it fail
- [X] T020 [P] [US6] Write test tests/r6/runner/test_bin_root.py (governance.r6_runner_bin_root: matching tree + clean committed root -> registered run proceeds and records each CLI's version JSON and informational sha256; record differing in build type, /fp mode, Qt flag or compiler -> refused; dirty root -> `not_run: dirty_tree`; fixture hash differing -> `not_run: fixture_mismatch`; a second registered run into the recorded result folder -> exit 7, files unchanged) and see it fail
- [X] T021 [US6] Implement scripts/r6/runner/build_check.py and wire registered-only checks (rules, build, fixture, clean tree) into scripts/r6/runner/cli.py

## Phase 9: User Story 7 - claim-table rules (P2)

- [X] T022 [US7] Write test tests/r6/runner/test_claim_table_rules.py (governance.r6_claim_table_rules_frozen: rules hash equals frozen.json; every required rule statement present; planted missing/changed rules -> registered run `not_run: rules_not_frozen`) and see it fail
- [X] T023 [US7] Write docs/lab/engineering/rounds/round6/claim-table-rules.md and record its sha256 with scripts/r6/runner/freeze.py --write

## Phase 10: Polish and verification

- [X] T024 Re-run `cmake --preset windows-msvc`, build Release below normal (-j 8); count check `ctest --preset windows-msvc-release -N -R "^(governance\.r6_runner|governance\.r6_runner_method_gate|governance\.r6_runner_raw_p_only|governance\.r6_runner_wrong_build|governance\.r6_runner_bin_root|governance\.r6_claim_table_rules_frozen|governance\.r6_runner_refuses_changed_hash|governance\.r6_runner_null_report|governance\.r6_stats_parity|core\.r6_stats_parity_reference)"` gives Total Tests: 10
- [X] T025 Run the ten named tests in windows-msvc-release (below normal, -j 8) and `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`; corpus single-reader scan (governance.r6_corpus_loader) and governance.r6_test_lists_per_area stay green
- [X] T026 Core-release build and tests: skipped (B6, the lead's gate covers); recorded "skipped (B6, gate covers)"
- [x] T027 Write evidence .autonomy/evidence/MG-666/runner-selftest.json (command, exit code, log sha256, revision per named test run; home path replaced by %USERPROFILE%)
- [x] T028 Checklist count: `grep -c "\- \[ \]" specs/666-mg-666-preregistered-experiment-runner/checklists/*.md` prints 0 for each file
- [x] T029 Merge main (one go, committed at once), Release build, full `ctest --preset windows-msvc-release -j 8` (offscreen, below normal), rerun load-related timeouts alone, update evidence, commit; P9 report

## Dependencies

- Phase 1 -> Phase 2 (stats) -> US1 -> US2 -> (US3, US4, US5, US6, US7 in any order; all edit cli.py/result.py, so sequential) -> Phase 10.
- [P] only on disjoint files: T004 with T005; T019 with T020.

## Implementation strategy

MVP = US1 + US2 (freeze check plus manifest on a dry run). Then outcomes, method gate, raw p, build checks and the
rules freeze; verification last.

## Phase 11: Convergence

- [X] T030 Record an exclusion in the planted E91 analysis (tests/r6/runner/fixtures/analyses/e91.py) and check its attempts.jsonl exclusion line and the result exclusion count in tests/r6/runner/test_null_report.py per US2/AC2 (partial)
