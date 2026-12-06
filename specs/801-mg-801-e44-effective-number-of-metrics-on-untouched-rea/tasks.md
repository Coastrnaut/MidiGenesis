# Tasks: E44 effective number of metrics on untouched realisations (MG-801, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e44-result.md
**Tests**: research.r6_e44 (named in the R6-149 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E44's entry sha256 e89739ee...91e unchanged
- [X] T002 Allow tests/r6/e44/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E44 analysis in scripts/experiments/") and add test_e44.py to the experiment-tests list in tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Tests first (research.r6_e44)

- [X] T003 [US1] Write tests/r6/e44/test_e44.py: simulated studio CLI (catalog; `validity matrix` per song and seed with planted columns: independent noise, copies, one unknown on more than 20% of realisations, one constant); independent columns -> ratio within 25% of their count, interval contains the estimate, support; copies -> one cluster and partners; unknown and constant metrics excluded and listed with unknown share
- [X] T004 [US1] Add to tests/r6/e44/test_e44.py: the fast ratio equals `effective_number(correlation_matrix(...))` to 1e-9 on planted tables with unknown, constant, tied and duplicated rows; a planted void control (control path forced off |rho| = 1) -> not_estimable
- [X] T005 [US2] Add to tests/r6/e44/test_e44.py: eigenvalue profile, components at 80% and 90%, Kaiser count, null block (shuffles, median, percentiles), per-seed stability with Rand index in [0, 1]
- [X] T006 [US3] Add to tests/r6/e44/test_e44.py: planted corpus with plans -> stratum block beside the primary, never pooled; a missing source -> stratum not_estimable with sources listed and the primary still support
- [X] T007 [US1] Add to tests/r6/e44/test_e44.py: missing command, excluded calls (timeout, crash), all songs excluded -> not_estimable; runner `validate` accepts every result; no network or process imports
- [X] T008 Register CTest research.r6_e44 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e44: OK", TIMEOUT 600)

## Phase 3: Analysis

- [X] T009 [US1] scripts/experiments/e44/analysis.py: catalog check, one `validity matrix --input <song> --seed <s> --json` call per song (tests/fixtures/r6/main/songs) and seed 20261203..20261207, exclusions (technical only), realisations.json
- [X] T010 [US1] scripts/experiments/e44/analysis.py: toolkit matrix and effective number on the realisation table, fast exact ratio, `cluster_bootstrap_ci` over songs (10,000, seed 20261203), duplicated-metric control, outcome mapping with "not_applicable: descriptive census" mde, matrix.json, DEVIATIONS
- [X] T011 [US2] scripts/experiments/e44/analysis.py: components at 80%/90%, clusters and partners, column-shuffle null (1,000, seed 20261203), per-seed stability with Rand index
- [X] T012 [US3] scripts/experiments/e44/analysis.py: recorded-plan stratum through `corpus.missing_local_sources` and `corpus.load(...).iter_records("cell")` (bindable cells of `corpus.LLM_ARMS`), each plan realised once at seed 20261203, point estimate only
- [X] T013 [US1] Bounded dry run of the real entry with the slot binaries in tests/r6/e44/test_e44.py (songs, seeds and resamples limited by text replacement; never of record; skip line without midigenesis_ws)

## Phase 4: Verification

- [X] T014 Build Release through the build token and run `ctest --preset agent-ninja-release -R "^(research\.r6_e44|governance\.r6_no_python_tooling|governance\.r6_test_honesty)$"`
- [ ] T015 [US4] RUN OF RECORD (OPEN, pre-build): after MG-769 passes, run `python -I scripts/experiments/run_experiment.py E44 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-44/ (result.md, manifest.json, realisations.json, matrix.json)

## Dependencies

T001-T002 -> T003-T008 -> T009-T012 -> T013 -> T014. T015 waits on MG-769.

## Implementation strategy

US1 (effective number, interval and control) first; US2 adds the structure secondaries; US3 the recorded stratum; the
run of record is the only open task.
