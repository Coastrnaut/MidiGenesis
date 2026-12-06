# Implementation Plan: E43 known-groups and graded sensitivity of metrics to their constructs

**Branch**: `feat/mg-800-824-paper-pipeline` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E43 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E43 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest, after the MG-776 unseal): a new registered analysis
scripts/experiments/e43/analysis.py calls `studio validity levels --input SONG --seed S --json` once per (song, seed)
for the holdout stratum H (primary) and the main stratum M (secondaries), takes the seed-mean value per level of every
metric, and computes per song the mean direction-signed Spearman rho of the declared (construct, metric) pairs minus
0.8; the primary is one one-sided exact Wilcoxon signed-rank p over the H song values with the Hodges-Lehmann shift.
M runs only when its regenerated level set equals the MG-717 frozen manifest. Pre-built before MG-769 and MG-776: the
test drives the analysis on a simulated studio CLI and dry-runs the real entry on a planted root whose holdout folder is
a synthetic stand-in (copies of two main-set songs under stand-in names, MG-776 unseal layout), bounded to two songs,
two constructs and one seed (never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`studio`, `exclude`, `check`, `fallback_active`); stats.py
(`spearman`, `wilcoxon_signed_rank`, `sign_test`, `hodges_lehmann`, `monotonicity`, `known_groups`,
`permutation_test`, `bh`, `power_wilcoxon`, `mde`); corpus.py (`holdout_verify`, `HOLDOUT_DIR`); the MG-717 manifest
tests/r6/metamorphic/levels/manifest.json and frozen.json; studio `validity levels` (MG-722)
**Storage**: results/E-43/ (result.md, songs.json, metrics.json, levels-manifest-h.json, deviations.md)
**Testing**: `research.r6_e43` (tests/r6/e43/test_e43.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: registered run 36 songs x 3 seeds = 108 levels calls (each 9 constructs x 6 levels x all
metrics); the dry run makes 2 x 2 calls bounded to two constructs
**Constraints**: no src/ change; offline; no process/socket module in the analysis; the real holdout never read before
the verified unseal; no helper name shadows a stats.py function
**Scale/Scope**: about 250 lines of analysis, 250 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS. Python only in scripts/experiments and
  tests: PASS (one new analysis file per entry, as every E-NN).
- No fabricated evidence: PASS (dry runs never of record; synthetic stand-in holdout only; run of record open until
  MG-769 and MG-776).

## Registered analysis (copied from E43, frozen entry sha256 `d6e6958e9c4b0340c00969a105bfa196ef1aa85649ab03a8ef1b147c917307a5`)

- **Primary metric**: per holdout song, the mean over all construct-declared metrics of the direction-signed Spearman
  rho between planted level and metric value, minus 0.8; one one-sided exact Wilcoxon signed-rank test over the 12
  song values, with the Hodges-Lehmann shift.
- **Analysis plan**: Hodges-Lehmann percentile bootstrap 95% CI (10,000, seed 20261203); raw p only (Holm once in
  R6-090, family C13-R1); fallback the exact sign test. Secondaries: song-cluster bootstrap intervals and permutation p
  per metric, BH q 0.05 within the entry (exploratory).
- **Methods**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, spearman, mann_whitney_auc,
  permutation_test, cluster_bootstrap_ci, bh_fdr. **Fallback**: sign_test.

## Preregistration mismatches (stated, the frozen entry is not edited)

1. The construct-to-metric map "frozen from R6-006" does not exist as a file: the metric cards state constructs in
   prose. The analysis declares the map (CONSTRUCT_MAP) before any run; the scripts hash recorded by the runner freezes
   it.
2. RT-C15-2 (self-calibrated recurrence bands) and RT-C16-1 (cross-part shuffled pairing) have no studio command on
   the current build: recorded as `not_estimable` secondaries with that reason.
3. Development finding: on the slot and main builds `studio validity levels` produces output hashes that do not
   reproduce the MG-717 frozen manifest (input sha256 of main-01 differs: the CLI's MGL import vs the core test's
   loader). The runner-side refusal is implemented as the entry requires; if the evidence build still differs, M is
   `not_estimable: level_set_mismatch` and the lead is told (handed to the lead in the report).

## Project Structure

```text
scripts/experiments/e43/analysis.py     registered analysis (new)
scripts/experiments/README.md           E43 row
tests/r6/e43/test_e43.py                research.r6_e43 (new)
tests/r6/experiments.cmake              test registration
```

## Design

1. Holdout: `analyze(ctx, holdout=None)`; with None, `corpus.holdout_verify(ctx.root)` must be `verified`, else
   `not_estimable` (reason names the verify outcome; zero studio calls); songs = sorted *.mgl of the folder.
2. `levels(ctx, song, seed)`: `validity levels --input SONG --seed S --json`; crash/timeout (code None or 1 or no
   envelope) -> excluded; returns the result document.
3. Per (stratum, song): table[construct][metric][level] = mean over seeds of known values; pieces with status
   `inapplicable` drop that construct for that song; per-seed output hashes kept for the manifest.
4. `signed_rho(values, direction)`: stats.spearman over levels 0..5 x direction; nan -> 0 (clarification 4).
5. Song value = mean of signed rho over declared pairs present - 0.8.
6. Primary on H: `one_sided` (wilcoxon or sign test when fallback active), `stats.hodges_lehmann`, MDE at n with
   stats.mde/power_wilcoxon; outcome per FR-005.
7. Controls: `constant` (0.0 everywhere) and `random` (random.Random(f"E43-control-{song}-{construct}-{seed}-{level}")),
   assessed with the same verdict rule on each stratum for every construct; a `holds` voids the test.
8. Per metric (declared pairs and controls): stats.monotonicity rows [(song, level, value)] -> verdict, sign-flip
   permutation p over per-song signed rhos, BH across the stratum's rows; stats.known_groups (level 5 vs 0, direction
   applied by swapping groups); leakage = mean signed rho of the metric over the other constructs.
9. M freeze: manifest sha256 equals frozen.json; per (song stem, construct) sha256("".join(out_sha + "\n" for level
   for seed)) equals the manifest entry; else M secondaries `not_estimable: level_set_mismatch`.
10. H manifest: same structure, written to levels-manifest-h.json with its sha256 in the result.

## Complexity Tracking

None.
