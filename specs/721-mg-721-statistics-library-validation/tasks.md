# Tasks: Statistics library validation (MG-721)

**Input**: specs/721-mg-721-statistics-library-validation/ (spec.md, plan.md, data-model.md, contracts/validate-cli.md)
**Tests**: requested by the spec (three named governance tests).

## Phase 1: Setup

- [x] T001 Create tests/r6/stats/reference/ and note the layout in scripts/experiments/README.md (validate paragraph)

## Phase 2: Foundational

- [x] T002 Add `binomial_exact`, Student t CDF (regularized incomplete beta), `cluster_mean_t`, `rule_of_three`, `fisher_exact`, `cohen_kappa` to scripts/experiments/stats.py with the FR-002 result records and the spec edge cases (p never above 1, pe = 1 undefined, n = 0 undefined, < 2 clusters undefined)
- [x] T003 Add `VALIDATED_METHODS` (20 ids -> function names, per spec Assumptions) and `CLUSTER_BOOTSTRAPS` (appended by `cluster_bootstrap_ci` on every call) to scripts/experiments/stats.py; log the new methods in `LOGGED_METHODS` under their ids (plan D8)

## Phase 3: User Story 1 - reference values (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^governance\.r6_stats_reference_values$"`

- [x] T004 [US1] Write tests/r6/stats/stats_reference.py (standard library only, imports nothing from scripts/experiments): one generator per id writing tests/r6/stats/reference/<id>.json (`mg.stats.reference/1`: id, function, source, tolerance `closed` 1e-6 or `resampled` 0.01, cases); published cases (Fisher tea, Student sleep data, Shrout-Fleiss ICC) carry their citation; exact bootstrap distributions for the resampled ids; `--write` and a check mode
- [x] T005 [US1] Run `python -I tests/r6/stats/stats_reference.py --write` to produce the 20 files in tests/r6/stats/reference/
- [x] T006 [US1] Add the reference checker `check_reference(doc)` to scripts/experiments/stats.py (calls the package function per case, compares per tolerance class; resampled: exact mass below/above the limits within 0.01 of the nominal tail)
- [x] T007 [US1] Add the `validate` sub-command to scripts/experiments/stats.py per contracts/validate-cli.md writing scripts/experiments/validated_methods.json (`mg.stats.validated_methods/1`; "ids equal VALIDATED_METHODS exactly"; min_clusters from the simulation record)
- [x] T008 [US1] Write tests/r6/stats/test_validation.py `--part reference`: every reference file passes; ids of the methods file equal VALIDATED_METHODS; regeneration of references and of validated_methods.json byte-identical; stats_reference.py imports nothing from scripts/experiments; planted wrong value detected; re-runs test_power.py and test_multiverse.py; evidence .autonomy/evidence/MG-721/stats-validation.json

## Phase 4: User Story 2 - cluster bootstrap coverage (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^governance\.r6_stats_cluster_bootstrap_sim$"`

- [x] T009 [US2] Add the coverage simulation to scripts/experiments/stats.py (plan D4 data models, seed_rep derivation, 16 cells x 1,000 replications x 999 resamples, <= 4 worker processes, Wilson D4 flag, min_clusters rule from the Clarifications) and `validate --simulate`
- [x] T010 [US2] Run `python -I scripts/experiments/stats.py validate --simulate` once to write tests/r6/stats/cluster_bootstrap_coverage.json and scripts/experiments/validated_methods.json
- [x] T011 [US2] Add `--part simulation` to tests/r6/stats/test_validation.py: re-run the first 20 replications of every cell and the Wilson D4 cell and compare hits; recompute coverage, MC SE = sqrt(c (1 - c) / 1000), min_clusters and the flag from the record; evidence .autonomy/evidence/MG-721/cluster-bootstrap-coverage.json

## Phase 5: User Story 3 - runner refusal (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^governance\.r6_runner_refuses_unvalidated_method$"`

- [x] T012 [US3] In scripts/experiments/run_experiment.py clear `stats.CLUSTER_BOOTSTRAPS` before the analysis and, for confirmatory entries, refuse after it with `method_not_validated: cluster_bootstrap_ci below <k> clusters` when a count is below `min_clusters` (or the row is not validated)
- [x] T013 [US3] Write tests/r6/runner/test_unvalidated_method.py with planted analyses in tests/r6/runner/fixtures/ (entry naming `bca_ci` refused before analysis; cluster bootstrap with 4 clusters refused; control at min_clusters passes; the planted root uses the real generated validated_methods.json); evidence .autonomy/evidence/MG-721/runner-refusal.json

## Phase 6: Polish

- [x] T014 Register the three tests in tests/governance/CMakeLists.txt (PASS_REGULAR_EXPRESSION, TIMEOUT 900; RUN_SERIAL where evidence files are shared)
- [x] T015 Add honesty-reasons entries for the new test scripts in tests/r6/end_user_paths/honesty-reasons.json and pins-manifest classes (`cmake -DCLASS=pins -P cmake/goldens_update.cmake`)
- [x] T016 Run the three named tests plus governance.r6_stats_* and governance.r6_runner_* and governance.r6_deviation_* through the build token

## Dependencies

T002-T003 before all stories; US1 (T004-T008) before US2's validate output (T010 needs T007); US3 needs T010's methods file. T004 and T009 can proceed in parallel (different files).

## Implementation strategy

MVP is US1 (reference values); then the simulation runs in the background while US3 is written.

## Implementation notes

- T008/T011/T013 evidence files are named after their tests: .autonomy/evidence/MG-721/r6_stats_reference_values.json,
  r6_stats_cluster_bootstrap_sim.json and r6_runner_refuses_unvalidated_method.json (local, gitignored).
- T013 refuses at min_clusters - 1 (11) rather than 4 clusters: the boundary case is the stronger check.
- Simulation result: min_clusters 12 (shift, ICC 0.3, k 8 covers 0.925 < 0.93); case-level Wilson on D4 covers
  0.725 and is flagged miscalibrated.
- T015: `goldens_update CHECK_PINS` reports OK (769 files); the new files are already covered, so the manifest is unchanged.
- T016: 22 governance tests (r6_stats_*, r6_runner_*, r6_deviation_*, r6_construct_*, r6_mtmm_*, r6_multiplicity_*,
  r6_multiverse, r6_power) pass through the build token; r6_stats_effects first failed because the extended call-log
  wrapper hid signatures (fixed with `__wrapped__`).

## Phase 7: Convergence

- [ ] T017 Record every two-stage cluster resample in `stats.CLUSTER_BOOTSTRAPS` from `_boot_values` (clusters given), not only from `cluster_bootstrap_ci`, so a cluster bootstrap inside another method (hodges_lehmann, rank_biserial_row, spearman_row, kendall_row with clusters) is gated, in scripts/experiments/stats.py; add a planted check to tests/r6/runner/test_unvalidated_method.py per FR-012 (partial)
- [ ] T018 Write the reference and simulation evidence as `stats-validation.json` and `cluster-bootstrap-coverage.json` in tests/governance/CMakeLists.txt per FR-015 (partial)
