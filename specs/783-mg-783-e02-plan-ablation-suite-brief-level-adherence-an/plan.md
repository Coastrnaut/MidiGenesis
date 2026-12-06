# Implementation Plan: E02 plan ablation suite, brief-level adherence and off-target effects

**Branch**: `feat/mg-783-812-experiment-prebuild2` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E02 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E02 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest): a new registered analysis scripts/experiments/e02/analysis.py
rewrites each plan into its ablations (flat, THEME stripped, REGISTER off, looped control), writes them with a sha256
manifest before any realisation, compile-checks each with `studio reproduce`, realises every arm with `studio
snapshot` (S3: five seeds; S1/S2: the cell seed), segments the realised notes (notes-only, parameters fixed in the
file), reads the realised key with `studio adherence` and the registry metrics with `studio metrics`, and writes the
primary (S3 full minus flat on brief-level form adherence: exact one-sided Wilcoxon raw p, Hodges-Lehmann shift with
a percentile bootstrap 95% interval, MDE), the THEME/REGISTER secondaries with ids, the key and metric off-target
TOST rows, the manipulation checks, S1/S2 off-target tables and the RT-C15-1/RT-C17-1 red-team rows. A small SMF
writer is added to smf.py for the RT-C17-1 note swap. Pre-built before MG-769: the test drives the analysis on a
simulated studio CLI with planted effects and dry-runs the real entry on two R6-004 songs and one seed (never of
record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (studio, exclude, check, seeds, out_dir, root, fallback_active);
corpus.py (loader, sidecar, `key_met`, `brief_targets`); stats.py (`wilcoxon_signed_rank`, `hodges_lehmann`,
`tost_paired`, `auc_mann_whitney`, `percentile_bootstrap_ci`, `sign_test`, `holm`, `power_wilcoxon`, `mde`); smf.py
(`read`, `notes`, `metre_map`, new `write`); studio `reproduce`, `snapshot`, `adherence`, `metrics`; fixtures
tests/fixtures/r6/main/{songs,sidecars}
**Storage**: results/E-02/ (result.md, ablations.json, realisations.json, pairs.json, offtarget.json, redteam.json,
deviations.md) and the ablated plans under the run's out folder
**Testing**: `research.r6_e02` (tests/r6/e02/test_e02.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: registered run 24 songs x 5 arms x 5 seeds = 600 snapshots plus 600 adherence and 120 metrics
calls (S3), under an hour on the evidence build; the dry run uses 2 songs and 1 seed
**Constraints**: no src/ change; offline; no process/socket module in the analysis; recorded sources never synthesised;
only declared stats methods (wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, tost,
mann_whitney_auc, holm; fallback sign_test) are called
**Scale/Scope**: about 300 lines of analysis, 30 lines in smf.py, 300 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS. Python only in scripts/experiments and
  tests, added to existing modules where possible (SMF writer in smf.py): PASS.
- No fabricated evidence: PASS (dry runs never of record; run of record open until MG-769; method notes for the
  segmentation file, reproduce vs snapshot and metrics vs analyze).
- Raw p only (MG-709): PASS (p only at primary.p_raw and secondaries[i].p_raw; the in-entry step-down is a flag).

## Registered analysis (copied unchanged from E02, frozen entry sha256 `92c294e4a4a315a945af0263a934d880081d0be526d8a8aaef236d8f3061bb28`)

- **Primary metric**: brief-level form adherence in S3 on a notes-only segmentation (segment count equal to the
  target section count; segment label sequence equal to the brief's section order up to relabelling), full minus
  flat-SECTION ablation.
- **Secondary metrics**: THEME and REGISTER ablations on the same measure (Holm within the entry); realised-key
  off-target equivalence (TOST margin 0.05); tempo and metre by construction; off-target registry metrics (TOST margin
  0.05 of the range); manipulation checks; S1 (Claude) and S2 (Qwen) off-target secondaries; loop-vs-form AUC with
  bootstrap CI; seam metrics; RT-C15-1 and RT-C17-1.
- **Analysis plan**: exact one-sided Wilcoxon signed-rank on paired brief means (raw p, adjusted once in R6-090 within
  C02-R1); Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, briefs resampled); TOST;
  fallback paired sign test.
- **Support predicate**: holm_p < 0.05 and hl_shift(full - flat) > 0.
- **Stopping rule**: fixed n. **Exclusion rules**: plan files whose sha256 differs from their cell excluded and listed;
  no exclusion based on a metric value.

Cited from the entry (not restated): design detail, power (d 0.55 family, 0.83 round), seeds and pinning, falsifier,
Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e02/analysis.py     registered analysis (new); DEVIATIONS: segmentation file, reproduce/snapshot,
                                        metrics vs analyze
scripts/experiments/smf.py              write(song) (new, used by RT-C17-1)
scripts/experiments/README.md           E02 row
tests/r6/e02/test_e02.py                research.r6_e02 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. Statements: the plan text is split into statements (comments dropped, lines joined while braces are open).
   Rewriters work on TRACK bodies split at top-level `;`. An ablation equal to the full text is `not_ablatable`.
2. Manifest: every ablated file written to out_dir/plans/<stratum>/<unit>.<arm>.mgl, sha256 recorded in
   ablations.json (with the analysis file's sha256) before the first snapshot; `reproduce --mgl F --seed S` refusal
   -> `uncompilable`, listed, dropped from that pair.
3. Realise: `snapshot --input F --seed S --out X.mid --overwrite`; crash/timeout -> ctx.exclude; segmentation per FR-003
   on smf.notes; score per FR-004; `adherence --plan F --brief B --score X.mid` -> realised_key.key, judged with
   corpus.key_met against the brief's key (S3 sidecar "C major" -> tonic and mode; S1/S2 prompt attributes); tempo and
   metre pass flags from score_vs_plan recorded as by-construction checks.
4. Metrics: `metrics --mgl F --seeds s1,...` (mean over the arm's seeds) per unit and arm.
5. Pairs: per stratum and ablation, unit-level values; S3 primary Wilcoxon p_greater (or sign_test p_greater when
   ctx.fallback_active), HL row, MDE = stats.mde(lambda d: power_wilcoxon(n, d)["power"]); THEME/REGISTER secondaries;
   step-down by stats.holm, recorded as `step_down_rejected` booleans; key TOST (flat) and metric TOSTs (raw rows in
   offtarget.json, only estimate/interval90/equivalent/outcome in the result).
6. Seam metrics: per ablation the paired mean difference of each `seam.*` value, descriptive.
   Manipulation checks: declared SECTION count (1 under flat), share of units where form.motif_recurrence falls under
   THEME, share where arrangement.register_collisions rises under REGISTER.
7. RT-C15-1: per repetition metric, separation max(AUC, 1 - AUC) of full vs looped over S3 units, percentile bootstrap
   over paired units. RT-C17-1: swap the notes of the first equal-length, different-TYPE section pair of the full
   realisation (the first seed), smf.write, adherence --plan full --score swapped -> score_vs_plan.sections.pass; rate.
8. S1/S2: sources absent -> each stratum `not_estimable` with coverage; else accepted cells by arm group (Claude:
   claude-direct-mgl, claude-tools; Qwen: local-llm, local-llm-tools), unit = prompt.
9. Outcome per FR-008; result keys validated by the runner (one p in primary).

## Complexity Tracking

None.
