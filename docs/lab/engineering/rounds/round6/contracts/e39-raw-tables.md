# E39 raw tables of the 17 confirmatory primaries (chore C13, amendment-queue item (h))

Research ruling: option 1 (research/paper 4e940a10c, deviation-log pre-run row; readiness section B row d642b14d9).
Research approved this mapping (816099b9c) and lead decisions 1-5 on 2026-12-06, with six conditions, each built and
tested (see "Research conditions" below).
Each source runner writes its per-unit raw table during its own run, as an added output only. It is not a source
deviation: nothing goes into a source's deviations.md (rule M-4 does not apply), and no preregistration, endpoint,
fixture or analysis choice changes. Research reviews this mapping before merge.

## Form (MG-714, unchanged)

`results/E-NN/raw.json`, schema `mg.multiverse.raw/1`, exactly as `stats.validate_multiverse` and E39 read it:
`preregistered` (the source's frozen level per E39 dimension), `skipped` (dimensions that do not apply), `reference`
(the one reference key) and `rows`, one per unit and seed: `unit`, optional `cluster`, optional `seed`, `status`
(`ok` or `technical_failure`) and `values` {reference: signed paired difference, or null = unknown}. The run's
manifest.json lists the file's sha256 under `raw_tables` {"raw.json": sha256}. A runner whose primary the form cannot
represent declares it (`RAW_TABLE_NOT_REPRESENTABLE` in its analysis.py); the manifest then holds
`raw_tables` {"not_representable": reason}. E39 lists such a primary as not covered with that reason (no label, so it
counts as mixed under M-2).

Common rules for every representable primary:

- Failed and unknown units stay as rows. A seed where an arm failed technically (crash, timeout, refused, missing
  output, uncompilable) is a `technical_failure` row. A unit the source drops as a whole after a failure (complete-case
  rule) has every row marked `technical_failure`, so `as_registered` reproduces the source and `failures_as_failures`
  counts them. A value the source cannot compute (an undefined measure) is null (`unknown`).
- Units a registered rule puts outside the primary's population (E17 voids and out-of-scope songs, E31 albums with a
  related-by-construction pair) are not units of the primary and have no row; the source result lists them.
- Frozen levels: `exclusions` as_registered, `unknown` exclude, `interval` percentile (every source uses a percentile
  bootstrap over its units; E50 resamples codes and is noted below).
- `test` and the estimate: E39's test level fixes the estimate (wilcoxon: Hodges-Lehmann; sign: median; permutation:
  mean). The frozen level is the one whose estimate is the source's estimate, so the preregistered specification
  reproduces the frozen estimate. Under the runner's sign-test fallback the source's estimate stays Hodges-Lehmann,
  so the level stays wilcoxon.
- `zeros`: the sources keep zero differences in the Hodges-Lehmann estimate and drop them in the Wilcoxon test; MG-714
  ties both to one dimension. The frozen level is `pratt` (zeros kept), so the estimate is reproduced; `drop` is the
  alternative level (lead decision, reversible; research to confirm).
- `aggregation` seed_mean (the sources take the seed mean per unit). E02, E17, E29 and E31 take each arm's seed mean
  over its own valued seeds and then the difference (`stats.raw_arm_rows`): when both arms are valued on the same seeds
  each row is that seed's difference (equal to the source up to float rounding; the baseline identity test allows
  1e-12); when one arm lost a seed the other kept, the lost seed is a technical_failure row and the rows of the seeds
  valued in both carry the unit's source value, so `as_registered` reproduces the source (lead decision, reversible).

## Mapping

| Entry | Primary key | Unit | Cluster | Seed | Value (signed paired difference) | Reference | Frozen levels (agg / zeros / test) | Skipped |
|---|---|---|---|---|---|---|---|---|
| E02 | E02.primary (C02-R1) | S3 song (R6-004 main-NN) | unit | runner's first 5 seeds | form-adherence score of the full plan minus the flat ablation at that seed (notes-only segmentation); null when the brief states no section order | `flat` | seed_mean / pratt / wilcoxon | - |
| E10 | E10.primary (C13-R3) | song | unit | 20261203..05 | exploit event (0/1) of the unguarded campaign minus that of random search at that seed; a song with any unobserved cell (complete-case rule) is technical_failure throughout | `random` | seed_mean / pratt / wilcoxon | - |
| E17 | E17.primary (C17-R3) | scored song (voids and out-of-scope songs have no row) | unit | 20261203..07 | cadence-at-boundary rate, boundary-aware minus default, at that seed; null when a mode has no boundary | `default` | seed_mean / pratt / wilcoxon | - |
| E29 | E29.primary (C06-R1) | brief (R6-004 song) | unit | runner's seeds | anytime AUC of L minus O (best-of-12 singles) at that seed | `O` | seed_mean / pratt / wilcoxon | - |
| E31 | E31.primary (C18-R2) | album brief without a related-by-construction pair | unit | runner's first 3 seeds | held-out cross-track link rate over chance, A minus B, at that seed; null when a link value is missing | `B` | seed_mean / pratt / wilcoxon | - |
| E43 | E43.primary (C13-R1) | holdout song (stratum H; written by the run of record only) | unit | none (seeds are averaged per level before rho) | mean direction-signed Spearman rho of the declared pairs minus 0.8; null when no declared pair is defined (inapplicable) | `threshold_0.8` | seed_mean / pratt / wilcoxon | aggregation |
| E47 | E47.primary (C04-R3) | song | unit | the one seed used (runner's first) | recall of critic@0.15 over the song's scored pairs minus its random-locator expectation; null when the song has no scored pair | `random_locator` | seed_mean / pratt / wilcoxon | aggregation |
| E50 | E50.primary (C05-R3) | error code | unit (= code) | none; one row per item of the code (items in the source's build order) | one-turn success of arm C minus arm B on the item (-1, 0, 1); technical_failure when an arm's attempt failed | `B` | seed_mean / pratt / permutation (the estimate is the mean of code means; the source's p is the cluster-mean t test, not an E39 level) | aggregation |
| E03 | E03.primary (C16-R1) | - | - | - | not representable: intersection-union primary over five parameters (the smallest per-parameter median of a per-song Spearman rho computed across all seeds and levels); the estimate is a level, not a signed paired difference, and no single reference reproduces it | - | - | - |
| E04 | E04.primary (C15-R2) | - | - | - | not representable: mean per-song recall tested against the fixed value 0.8 with a one-sided cluster-level t test; the estimate is a level (recall), not a signed paired difference, and the t test is not an E39 level | - | - | - |
| E05 | E05.primary (C05-R2) | - | - | - | not representable: binomial false-pass rate over 600 invalid items against 0.05 (exact one-sided binomial test, Wilson interval); no paired units | - | - | - |
| E06 | E06.primary (C07-R3) | - | - | - | not representable: binomial false-refusal rate of the adjacent locks-on pairs against 0.10 (exact one-sided binomial test); no paired units | - | - | - |
| E08 | E08.primary (C09-R1) | - | - | - | not representable: binomial rate of histories with a lost or corrupted revision against 0.01 (exact one-sided binomial test, rule of three); no paired units | - | - | - |
| E52 | E52.primary (C01-R4) | - | - | - | not representable: binomial exact accuracy of the notes-only estimator on K1 at 8 bars against 0.90 (exact one-sided binomial test); no paired units | - | - | - |
| E59 | E59.primary (C13-R1) | - | - | - | not representable: two-sample composite AUC of the songs over each generator's controls against 0.75 (bootstrap, each sample resampled on its own), intersection-union over three generators; no paired units | - | - | - |
| E63 | E63.primary (C01-R3) | - | - | - | not representable: difference of the means of two independent prompt sets (held-out minus tuning) against the margin -0.15 (two-sample bootstrap); no paired units | - | - | - |
| E32 | E32.primary (C18-R4) | - | - | - | no runner on main yet (scripts/experiments/e32 does not exist): E39 lists it as `no recorded run`. Its registered primary (per-song recall against 0.8, one-sided cluster-level t test) is a level against a fixed value like E04, so the runner that lands should declare it not representable | - | - | - |

Totals: 8 representable (E02, E10, E17, E29, E31, E43, E47, E50); 9 not covered: 8 declared not representable by
their runners (E03, E04, E05, E06, E08, E52, E59, E63) and E32, which has no runner yet and is named by E39 with its
pending reason (`NOT_REPRESENTABLE_PENDING`; a declaration in E32's own manifest takes precedence once it runs).

## Research conditions (2026-12-06) and where they are met

1. Zeros: E39 copies the frozen estimate and raw p from the source's result.json into frozen-beside.json (never into
   result.json, which carries no p), reports `zero_differences` per primary and states in `zeros_note` that the
   preregistered specification's p may differ from the source's. Test: research.r6_e39.
2. E50: `substitute_test_level` labels permutation as the substitute level reproducing the estimand (mean of the code
   means); the label uses the sign only. Test: research.r6_e39.
3. A frozen estimate with |estimate| <= 1e-12 has sign zero (label not_estimable, no share); never rounded to a sign.
   Test: research.r6_e39.
4. The 9 not-covered primaries are listed in E39's `not_run` and `not_covered` (m2 mixed) with their reasons; the
   schema is not widened. Test: research.r6_e39.
5. Holdout: every test uses dev fixtures or the synthetic stand-in; nothing in C13 reads out/r6-holdout. E43 writes
   raw.json only in its run of record (`of_record`); research.r6_e43 checks it is absent in the dev run and checks the
   table on the stand-in with the switch forced.
6. Registered exclusions have no row (E17 voids and out-of-scope songs, E31 related albums); failed or unobserved
   units are technical_failure rows (E10 complete-case drops); `as_registered` reproduces the source (baseline
   identity in each research.r6_eNN).

## Checks (tests)

Each representable runner's test (research.r6_eNN, helper `raw_table_checks` in tests/r6/runner/entry_plant.py) runs
a dev-fixture scenario with a planted failure twice, with and without the table: result.json content (outcome, estimate, raw p, the p values R6-090 adjusts) is identical; E39's declaration of
the written table, run on the preregistered specification, gives the frozen estimate (baseline identity, 1e-12); a
planted failure or unknown unit is a row, not dropped. research.r6_e39 checks that a source declaring
`not_representable` is listed as not covered with its reason. A runner-level check confirms that the manifest gains
only `raw_tables`. Dev fixtures only, never R6-004 holdout material.
