# Implementation Plan: Effect sizes with cluster bootstrap, BCa and Newcombe intervals

**Branch**: `feat/mg-708-722-stats-validity` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/710-mg-710-effect-sizes-with-cluster-bootstrap-bca-and-newc/spec.md (MG-710, R6-124)

## Summary

All effect functions go into `scripts/experiments/stats.py` as one new "Effect sizes" section. One private resampling
routine `_draw(rng, items)` (n draws with replacement through `RandomStream.range`, the existing draw order) is used by
`bootstrap_ci`, `bootstrap_rank_biserial`, `spearman_bootstrap_ci` (unchanged results) and by the new
`percentile_bootstrap_ci(units, stat)` and `cluster_bootstrap_ci(clusters, stat)` (two-stage: clusters, then units).
Effect functions return an effect row (`effect_row(...)`): Hodges-Lehmann (paired and two-sample), matched-pairs
rank-biserial with zeros, unpaired and paired risk differences with Newcombe intervals, McNemar conditional odds ratio
with a Clopper-Pearson interval, Spearman and Kendall tau-b with bootstrap intervals, ICC(1) with variance components,
and `bca_ci` (sensitivity only). A reference file `tests/r6/stats/effects_reference.json` holds only the published
values with their locators; `tests/r6/stats/test_effects.py` checks them, recomputes every other value by an
independent hand computation, and runs the planted 8 x 10 clustered table. CTest `governance.r6_stats_effects`.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I`; CMake for ctest registration
**Primary Dependencies**: stats.py (RandomStream, quantile7, wilson, wilcoxon signed ranks, spearman, kendall_tau_b)
**Storage**: tests/r6/stats/effects_reference.json (published values only); evidence
`.autonomy/evidence/MG-710/effects-selftest.json`
**Testing**: governance.r6_stats_effects; governance.r6_stats_parity and governance.r6_stats_power must stay green
**Target Platform**: Windows x64, Python 3.10+
**Project Type**: experiment statistics package
**Performance Goals**: test under 120 s (bootstraps of 10,000 resamples on tables of at most 80 units)
**Constraints**: offline; standard library only; no new module; BCa and Newcombe never validated method ids
**Scale/Scope**: about 12 functions, one test file

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | experiments Python exception; ctest registration |
| II Offline deterministic | PASS | seeded RandomStream, quantile7 |
| III Modular | PASS | one resampling routine, one package |
| V Test-first | PASS | published and hand-computed tables, planted clustered table |
| VI Honest quality | PASS | zeros, n units, n clusters and method on every row; BCa labelled sensitivity |
| VII Provenance | PASS | published values carry their locators |

Post-design re-check: PASS.

## Project Structure

```text
scripts/experiments/stats.py           (+ _draw, percentile_bootstrap_ci, cluster_bootstrap_ci, bca_ci, effect_row,
                                          hodges_lehmann, rank_biserial_row, risk_difference, paired_risk_difference,
                                          clopper_pearson, mcnemar_odds_ratio, spearman_row, kendall_row, icc1)
scripts/experiments/README.md          (effect section)
tests/r6/stats/effects_reference.json  (new; published values + locators)
tests/r6/stats/test_effects.py         (new)
tests/governance/CMakeLists.txt        (governance.r6_stats_effects)
```

## Complexity Tracking

None.
