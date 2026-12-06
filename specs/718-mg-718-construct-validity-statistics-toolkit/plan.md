# Implementation Plan: Construct-validity statistics toolkit

**Branch**: `feat/mg-714-733-multiverse-cards` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/718-mg-718-construct-validity-statistics-toolkit/spec.md (MG-718, R6-146)

## Summary

A "Construct validity" section in `scripts/experiments/stats.py` (the one statistics package; lead brief and owner
rule 2026-12-05: Python brief, in few files, so no separate mtmm.py). It adds only: `auc_mann_whitney`, `cliffs_delta`,
`known_groups` (AUC and Cliff's delta rows with song-cluster bootstrap intervals through `cluster_bootstrap_ci`),
`monotonicity` (Spearman rho through the package `spearman`, song-cluster bootstrap, isotonic violation count, dead
zones), `pearson_r` (secondary only; named apart from the clean-room `pearson` of theory_reference.py, an independent oracle), `correlation_matrix` (Spearman, pairwise deletion with counts, > 20% unknown or
constant metrics excluded and listed), `jacobi_eigenvalues`, `average_linkage` / `clusters_at`, `effective_number`
(participation ratio primary, Kaiser count, cluster count at |rho| >= 0.8) with `effective_number_ci` (songs resampled
through `cluster_bootstrap_ci`), `song_means`, `mtmm` (convergent, heterotrait-monomethod, heterotrait-heteromethod
means, Campbell-Fiske criteria 1-4), and the readers `levels_rows` / `matrix_table` for the JSON of
`studio validity levels` and `studio validity matrix`. Tests: `tests/r6/metamorphic/stats/test_construct_stats.py`
with `--part construct` (governance.r6_construct_stats) and `--part mtmm` (governance.r6_mtmm_stats) against
`tests/r6/metamorphic/stats/expected.json` (hand-computed values with their derivations), plus a definition scan.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I`; CMake only for ctest registration
**Primary Dependencies**: stats.py `spearman`, `cluster_bootstrap_ci`, `percentile_bootstrap_ci`, `mean`, `median`, `effect_row`
**Storage**: tests/r6/metamorphic/stats/expected.json; evidence `.autonomy/evidence/MG-718/construct-stats-selftest.json`
**Testing**: governance.r6_construct_stats, governance.r6_mtmm_stats; existing governance.r6_stats_* stay green
**Target Platform**: Windows x64, Python 3.10+
**Project Type**: experiment statistics package
**Performance Goals**: each test under 60 s
**Constraints**: offline; deterministic (bootstrap seed 20261203); no numpy; no product code
**Scale/Scope**: about 16 functions in one section, one test program, one expected-values file

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | experiments Python exception; ctest registration only |
| II Offline deterministic | PASS | package RandomStream seed 20261203; no network |
| III Modular | PASS | one package; resampling/Spearman reused, never copied; definition scan |
| V Test-first | PASS | hand-computed tables fail without the functions |
| VI Honest quality | PASS | metrics are diagnostics; not-estimable cases carry reasons |

Post-design re-check: PASS.

## Project Structure

```text
scripts/experiments/stats.py                         (+ construct-validity section)
scripts/experiments/README.md                        (section paragraph)
tests/r6/metamorphic/stats/expected.json             (new: small tables, hand values, derivations)
tests/r6/metamorphic/stats/test_construct_stats.py   (new: --part construct|mtmm)
tests/governance/CMakeLists.txt                      (governance.r6_construct_stats, governance.r6_mtmm_stats)
tests/r6/end_user_paths/honesty-reasons.json         (test_construct_stats.py)
```

## Assumptions

- A1: Effective number primary = participation ratio (sum lambda)^2 / sum lambda^2 of the Spearman matrix eigenvalues;
  Kaiser count (lambda > 1) and the cluster count at |rho| >= 0.8 (average linkage cut at distance 0.2) beside it.
- A2: AUC = P(high > low) + 0.5 P(tie); Cliff's delta = 2 AUC - 1 (identity, so one computation).
- A3: Song-cluster bootstraps use the package's two-stage `cluster_bootstrap_ci` (songs, then values within a drawn
  song); the effective-number interval resamples songs (one vector per song, so the second stage is the identity).
  Default 10,000 resamples, seed 20261203; callers may pass fewer.
- A4: Monotonicity: rho over all (level, value) pairs; isotonic violations per song between adjacent levels present in
  that song (mean of repeated values), counted when direction x (next - previous) < 0; a dead zone is an adjacent
  level pair whose across-song mean values differ by at most 1e-12.
- A5: Average linkage merges the closest pair (ties: the pair whose first member sorts first by name); heights are the
  mean pairwise distance 1 - |rho| between the members.
- A6: Campbell-Fiske criteria on signed rho (callers orient metrics so the construct increases): (1) convergent > 0;
  (2) convergent > every heterotrait-heteromethod value sharing a metric with it; (3) convergent > every
  heterotrait-monomethod value sharing a metric with it; (4) pattern: Spearman between the heterotrait vectors of
  every two blocks, mean reported (not estimable below 3 traits). Counts passed / total per criterion.
- A7: Unknown: pairwise deletion; a metric unknown on more than 20% of the songs (missing or null) is excluded and
  listed with the share; a constant metric is excluded and listed.

## Known issues

- Analyze MEDIUM I1: the R6-146 plan text names scripts/experiments/validity.py and mtmm.py; the toolkit is a stats.py
  section instead (lead brief and owner rule 2026-12-05: statistics in the one package, Python in few files). The
  functions and test names are unchanged.
- validity.py `pearson_scores` keeps its own inner correlation: it is the independent key-finding reference of MG-725
  (a separate oracle by design), not a statistics routine of the toolkit; the scan covers package names only.

## Complexity Tracking

None.
