# Tasks: `studio stats paired` (MG-899)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-paired.md, quickstart.md
**Tests**: requested by the spec (FR-007, FR-008, FR-012; SC-001..SC-005)

## Phase 1: Setup

- [X] T001 Add the shared numerics, bootstrap engine and paired API declarations to include/midigenesis/analysis/experiment_stats.h (quantile7, mean, median, finite, phi, phiInv, zOf, binomCdf, equivalenceOutcome, effectRow, bootValues, limits, percentileBootstrapCi, clusterBootstrapCi, signedRanks, wilcoxonSignedRank, rankBiserial, signTest, permutationTest, walshMedian, hodgesLehmann, hodgesLehmannClustered, hlExactInterval, tostPaired, powerWilcoxon, mde)

## Phase 2: Foundational

- [X] T002 Implement src/analysis/experiment_stats_paired.cpp statement by statement after stats.py (research.md D1: CPython sum, plain loops, Python min/max order, stable sorts; D3 Pratt above 300 raises; D4 cached critical W+), and reconfigure the Ninja preset so the glob picks it up

## Phase 3: User Story 2 - reference fixtures (P1)

**Goal**: the library reproduces the five MG-721 reference files. **Independent test**: core.r7_stats_paired.

- [X] T003 [US2] Add mode `reference_paired <reference dir>` to tests/r6/stats/r7/r7_stats_check.cpp: the REFERENCE_CALLS of wilcoxon_signed_rank_exact, sign_test, permutation_test, hodges_lehmann (resamples 1) and tost with the stats.py `_close` rule (case tolerance, default 1e-6; null expected means NaN), method ids checked against validatedMethods()
- [X] T004 [US2] Register core.r7_stats_paired in tests/core/CMakeLists.txt over tests/r6/stats/reference

## Phase 4: User Story 1 - the command (P1)

**Goal**: `studio stats paired` on both hosts. **Independent test**: cli.r7_stats_paired and governance parity.

- [X] T005 [US1] Add `stats paired` to src/cli/studio_stats.cpp: closed params schema per data-model.md (test enum wilcoxon|sign|permutation; zero_method enum wilcox|pratt|drop; alternative enum two-sided|greater|less; resamples integer >= 1; seed integer >= 0; level, mde_power, alpha in (0, 1); reps integer >= 1; tost_margin number), `--data` merge (duplicate key exit 2 studio.usage.params; unreadable or non-object file exit 2 studio.usage.data), result mg.stats.paired/1, estimable/reason, hl, mde (value, reached, note, n, target, alpha, reps, seed, bound 5.0, tol 0.005), tost, overrides, refusals, oracle errors exit 1 studio.stats.oracle_error; catalog record with executed examples
- [X] T006 [US1] Map the stats options to params in src/cli/studio_core.cpp (--data, --test, --zero-method, --alternative, --resamples, --seed, --level, --mde-power, --alpha, --reps, --tost-margin; numbers parsed; `hl` added to the flag set)
- [X] T007 [US1] Grow tests/r6/runner/test_stats_parity.py: for every reference case of the five methods and synthetic cases (ties, zeros, Pratt, 310 pairs, 20 permutation pairs, clusters, TOST margins, MDE on 12 pairs with reps 200) build the expected result from stats.py and compare with `studio stats paired` field by field (exact floats, int/float type, NaN/inf as null), with a planted perturbation

## Phase 5: User Story 3 - refusals and not estimable (P2)

- [X] T008 [US3] Add tests/r6/stats/r7/cases/paired.txt (captured: wilcoxon with hl, mde and tost; sign pratt; permutation exact and sampled; clusters with hl; empty; all zeros; overrides; refusals: unknown test, one-sided permutation, margin 0, unknown param, missing input, data file duplicate key) with development and synthetic data files under tests/r6/stats/r7/data/, write captures from the real host (-DWRITE=ON) and add `paired` to the cli.r7_stats_ foreach in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T009 Regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit and the scripts/experiments/studio.py client api block through their generators
- [X] T010 Build Release; run core.r7_stats_paired, cli.r7_stats_paired, governance.r6_stats_parity, governance.r7_stats_no_std_distributions (FR-013: the new file is in its scan) and the governance/docs suite through the build token; time one `stats paired` call with hl and mde on 50 synthetic differences (SC-004, under 30 s); record results in the commit

## Dependencies

T001 -> T002 -> (T003, T004) and (T005 -> T006 -> T007, T008) -> T009 -> T010. US2 and US1 share only the library.

## Parallel examples

T003 and T005 touch different files once T002 builds; T008's case file can be written while T007 is written.

## Implementation strategy

MVP: the library plus core.r7_stats_paired (US2) proves the port; then the command and the parity growth (US1); then
the refusal cases and captures (US3).

## Analysis (speckit-analyze 2026-12-07)

| id | severity | finding | fix |
|---|---|---|---|
| E1 | MEDIUM | SC-004 (30 s bound) had no task measuring it | T010 times the 50-difference call |
| E2 | LOW | FR-013 (no standard-library distributions) not named in a task | T010 runs governance.r7_stats_no_std_distributions |

Coverage: FR-001..FR-013 and SC-001..SC-005 each map to at least one task (FR-001/002/003/004/005/009/010/011 T005-T006;
FR-006 T002, T007; FR-007 T003-T004; FR-008 T007; FR-012 T008; FR-013 T002, T010; SC-001 T004; SC-002 T007; SC-003 T008;
SC-004 T010; SC-005 T010). No constitution conflict, no duplication, no unresolved placeholder. 13 requirements,
5 success criteria, 10 tasks, coverage 100%, critical issues 0.
