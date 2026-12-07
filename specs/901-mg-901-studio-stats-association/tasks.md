# Tasks: `studio stats association` (MG-901)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-association.md, quickstart.md
**Tests**: requested by the spec (FR-010, FR-011, FR-015; SC-001..SC-005)

## Phase 1: Setup

- [X] T001 Add the association API to include/midigenesis/analysis/experiment_stats.h (ranks, spearman, kendallTauB, pearsonR, bootIndexed, spearmanRow, kendallRow, icc1, aucMannWhitney, cliffsDelta, knownGroups, cohenKappa, tSf, clusterMeanT, correlationMatrix, jacobiEigenvalues, averageLinkage, clustersAt, effectiveNumber, effectiveNumberCi, songMeans, mtmm)

## Phase 2: Foundational

- [X] T002 Implement src/analysis/experiment_stats_association.cpp statement by statement after stats.py (research.md D1 index bootstrap with drawIndices/drawClusterUnits, D2 numbers, D3 string order and the `k:song` keys, D4 Jacobi and linkage keys, D5 kappa categories by str) and reconfigure the Ninja preset

## Phase 3: User Story 2 - reference fixtures (P1)

**Goal**: the library reproduces the six reference files. **Independent test**: core.r7_stats_association.


- [X] T003 [US2] Add mode `association <reference dir>` to tests/r6/stats/r7/r7_stats_check.cpp: the REFERENCE_CALLS of spearman, kendall_tau_b, icc_oneway (resamples 1), mann_whitney_auc, cohen_kappa and cluster_mean_t with the `_close` rule and VALIDATED_METHODS ids
- [X] T004 [US2] Register core.r7_stats_association in tests/core/CMakeLists.txt

## Phase 4: User Story 1 - the command (P1)

**Goal**: `studio stats association` on both hosts. **Independent test**: cli.r7_stats_association and governance parity.


- [X] T005 [US1] Add `stats association` to src/cli/studio_stats.cpp: closed params schema per data-model.md (method enum; per-method params, params of another method refused; one input shape per method; x/y finite numbers; ratings all strings or all integers; table {metric: {song: number|null}}; resamples >= 1, seed >= 0, level in (0, 1), max_unknown and min_abs_rho in [0, 1]), result mg.stats.association/1 per the contract, overrides, oracle errors exit 1; catalog record with executed examples
- [X] T006 [US1] Map --method in src/cli/studio_core.cpp's stats option block
- [X] T007 [US1] Grow tests/r6/runner/test_stats_parity.py: every reference case of the six methods and synthetic cases (ties, constant side, different lengths, interval rows with resamples 400, clusters of pairs, ICC unbalanced and one cluster, known groups with 1 and 3 songs, kappa strings and integers 2/10, cluster mean t with mu, matrix with exclusions, Pearson, effective number, linkage ties, ci with resamples 60, records, MTMM 3 traits x 2 methods) compared field by field, with a planted perturbation

## Phase 5: User Story 3 - edge cases and refusals (P2)

**Goal**: stats.py behaviour on ties, constant columns, missing values; refusals exit 2. **Independent test**: the cli cases.


- [X] T008 [US3] Add tests/r6/stats/r7/cases/association.txt (captured: spearman with interval, kendall with clusters, constant side, icc, auc, cliff known groups, kappa, cluster mean t, matrix with effective number and ci, mtmm; refusals: unknown method, param of another method, two input shapes, string in x, mixed ratings, bad table value, resamples 0) with data files under tests/r6/stats/r7/data/, write captures from the real host and add `association` to the cli.r7_stats_ foreach in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T009 Regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit and the scripts/experiments/studio.py client api block through their generators
- [X] T010 Build Release; run core.r7_stats_association, cli.r7_stats_association, governance.r6_stats_parity and governance.r7_stats_no_std_distributions through the build token; confirm stats.py is unchanged against main (FR-016); time a 10 x 40 matrix with effective number and linkage (SC-004, under 5 s); record results in the commit message of tests/r6/stats/r7/captures/

## Dependencies

T001 -> T002 -> (T003, T004) and (T005 -> T006 -> T007, T008) -> T009 -> T010.

## Parallel examples

T003 and T005 touch different files once T002 builds; T008's case file can be written while T007 is written.

## Implementation strategy

MVP: library plus core.r7_stats_association (US2); then the command and parity (US1); then edge cases and captures (US3).

## Analysis (speckit-analyze 2026-12-07)

| id | severity | finding | fix |
|---|---|---|---|
| B1 | MEDIUM | FR-012 said "outside their ranges" for level, max_unknown and min_abs_rho without the ranges | FR-012 names (0, 1) and [0, 1] (as data-model.md) |

Coverage: FR-001..FR-016 and SC-001..SC-005 each map to at least one task (FR-001..FR-008, FR-012..FR-014 T005-T006;
FR-009 T002, T007; FR-010 T003-T004; FR-011 T007; FR-015 T008; FR-016 T002, T010; SC-001 T004; SC-002 T007; SC-003
T008; SC-004 T010; SC-005 T010). No constitution conflict, no duplication, no unresolved placeholder. 16 requirements,
5 success criteria, 10 tasks, coverage 100%, critical issues 0.

## Phase 7: Convergence

- [X] T011 Refuse (exit 2 studio.usage.params) entries of `groups`, `high`, `low`, `songs` and cluster_mean_t `clusters` that are not numbers (null and strings; booleans stay numbers as Python's) in src/cli/studio_stats.cpp, with refusal cases in tests/r6/stats/r7/cases/association.txt per FR-012 (partial) (resolved by the 2026-12-07 clarification: inline entries are refused by the params schema, exit 2 studio.usage.params; a --data file keeps stats.py `_finite` dropping, parity cases icc/auc/cluster-t-nonnumbers)
- [X] T012 Add synthetic parity cases for x and y of different lengths, tied linkage heights and an MTMM with 3 traits and 2 methods to tests/r6/runner/test_stats_parity.py per FR-011 (partial)
