# Implementation Plan: E29 autonomous loop vs one-shot best-of-N at matched compute (MG-787, pre-build)

**Branch**: `feat/mg-763-788-auto-album-impl` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e29/analysis.py` implements E29's registered analysis for the R6-002 runner. For each R6-004
brief (its MGL song as the plan, its sidecar as the brief targets) and each of the 5 seeds it imports one workspace
(`ctx.workspace_import`) and runs the arms through `midigenesis_ws studio auto run` (`--arm loop`, `resample`,
`greedy`, `single`), reading each run's evaluations from `studio auto log` (the per-check results of every evaluation)
and its points from `studio auto curve`. O (best-of-12) is 12 `single` runs at seeds seed..seed+11 in seed order (the
same realisations, check and lexicographic order the `best-of-n` arm uses internally, with every evaluation's checks
visible). From the traces it computes the primary (brief-level anytime AUC of the best-so-far note-level share over
evaluations 1-12, L minus O), the seed-sensitivity census k, the secondaries, the stop-rule table, the
failed-constraint case table and the guard report. `tests/r6/e29/test_e29.py` runs it on a simulated studio CLI
(`research.r6_e29`) and dry-runs the real entry bounded to one brief and one seed (`research.r6_e29_dry_run`). The run
of record stays open (MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: runner context (`ctx.studio`, `ctx.workspace_import`, `ctx.exclude`, `ctx.check`), `stats.py`
**Storage**: run folder written by the runner (out/r6-dry for dry runs; results/E-29 for the run of record)
**Testing**: CTests `research.r6_e29` and `research.r6_e29_dry_run` (tests/r6/experiments.cmake)
**Target Platform**: Windows x64; the analysis is platform-neutral
**Project Type**: registered experiment analysis + test
**Performance Goals**: the bounded dry run (one brief, one seed, budget 12) under 300 s on the slot build
**Constraints**: product only through `ctx.studio`; no network or process module in the analysis; offline, 0 USD
**Scale/Scope**: analysis about 300 lines, test about 250 lines, one CMake block, one allow-list line

## Registered analysis (E29, entry sha256 3a60bc9f...0893)

Copied unchanged from docs/lab/round6/experiments-r6.md#e29 (P6):

- **Primary metric**: Brief-level anytime AUC: the mean over evaluations 1-12 of the best-so-far note-level
  satisfaction (share of the note-level fields both strategies can change, realised key by KeyEvidence::NotesOnly and
  chord fit, satisfied by the best candidate after each evaluation; O's 12 realisations taken in their frozen seed
  order), mean over the 5 seeds, L minus O. Plan-level fields (tempo, metre, length, sections) are excluded from the
  primary and stated as such: they do not vary with the engine seed, so best-of-N over seeds can never fix them while
  located repair edits the field directly, which would make L above O by construction; they are reported as a
  by_construction check.
- **Analysis plan**: Exact Wilcoxon signed-rank on paired brief rates, Hodges-Lehmann shift with percentile bootstrap
  95% CI (10,000, seed 20261203, briefs resampled); raw p recorded by the runner and adjusted once in R6-090 within
  family C06-R1 for the primary (one-sided, L above O); secondaries Holm within the entry; rerun census as counts;
  pre-named fallback if the runner refuses Wilcoxon: paired sign test.
- **Stopping rule**: Fixed n; every brief x seed x arm cell runs once; traces computed once; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded;
  every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build
  (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003);
  fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. No provider call in
  Round 6: model evidence comes only from recorded data (the MG-286 cells and accepted MGL files and the MG-642
  stages, read through the recorded-plan corpus loader) with their recorded model ids and dates; the deterministic
  scripted mock (R6-032) is a pipeline check, never reported as a model result; zero outbound connections; no silent
  provider fallback or switch; no automatic resend of uncertain requests. A paid or live-local arm is an optional
  extension (not part of pass; needs a new owner cap).

Cited from the entry: weight contrast; claim family C06-R1; moves C06-R1; methods wilcoxon_signed_rank_exact,
hodges_lehmann, percentile_bootstrap_ci, exact_mcnemar, holm; fallback method sign_test; support predicate
`holm_p < 0.05 and hl_shift(L - O) > 0 on the anytime AUC (evaluations 1-12)` (the runner records the raw p; the
predicate is evaluated on the raw p here and on the Holm-adjusted p in R6-090); outcome classes `support`, `null`, `contrary`, `not_estimable` (spec FR-005) and `not_run` (runner refusals,
a blocker).

## Design

1. Units: the 24 R6-004 songs (tests/fixtures/r6/main/songs/main-NN.mgl) with their sidecars
   (sidecars/main-NN.targets.json) as `--brief`; seeds = the runner's seed list (5 seeds of the 20261203 family).
2. Per brief x seed: a fresh workspace (`ctx.workspace_import`), then `studio auto run --provider offline --plan SONG
   --brief SIDECAR --budget {"evaluations":12} --stop {"max_iterations":12,"patience":12} --arm A --seed S` for A in
   loop, resample, greedy, single; L again with `{"evaluations":24}` for the stop-rule traces; O = 12 `single` runs at
   seeds S..S+11. Each run's `auto log --run N` gives the evaluation records (every step carrying `evaluation`);
   `auto curve --run N` is read for the anytime points (cross-check of the evaluation count).
3. Note-level share per evaluation: checks `brief.key` and `chord_fit.*` satisfied over their count; best-so-far over
   the evaluations in order; a run that stops early carries its last best-so-far to evaluation 12; AUC = mean over
   evaluations 1-12.
4. Census k: briefs whose O single-pass note-level share takes more than one value over the 12 O seeds of any seed;
   k < 5 -> `not_estimable`, reason "not testable on this fixture set".
5. Primary: d = per-brief (seed mean AUC L) - (seed mean AUC O); `stats.wilcoxon_signed_rank` p_greater (sign test
   when `ctx.fallback_active`), `stats.hodges_lehmann`; MDE by `stats.mde`/`power_wilcoxon`; outcome: support when
   p < 0.05 and HL > 0 (raw support predicate; Holm later), contrary when HL < 0 and the 95% interval lies entirely
   below 0, null otherwise (the runner accepts one raw p on the primary, MG-709).
6. Secondaries (Holm within the entry, applied in R6-090; the result carries each secondary's raw p once under its id
   in `secondaries`): end-of-budget full note-level satisfaction rate per arm; evaluations to first
   full satisfaction; L vs R, L vs G, L vs S on the AUC; guards (recurrence `guard_flagged`, seam values) per arm with
   the seam ids read by L/R/G (any `seam.*` check id in their evaluations) listed in the manifest block
   `objective_seam_ids` and dropped from the guard report; failure counts per located taxonomy code (`fault.code`);
   plan-level fields as a by_construction check.
7. Stop-rule table on the 24-evaluation L traces (iteration = one evaluation record): fixed-k for k in 1, 2, 3, 4, 8;
   patience 1, 2, 3 x margin 0, 0.01; default D (target, or patience 2 at margin 0.01, or 8 iterations, or budget);
   hindsight oracle; per rule mean satisfaction at stop, evaluations used, regret vs oracle; D minus fixed-8
   non-inferiority (margin -0.05, one-sided bootstrap lower bound). Rerun census: 10% of the brief x seed cells
   (every 10th in frozen order, at least 1) rerun with `{"patience":2,"margin":0.01,"max_iterations":8}` must give the
   truncated trace's revisions.
8. Failed-constraint cases: the first 48 brief x seed x O-seed single realisations (frozen order) failing exactly one
   note-level check; for each the L and R traces at that seed: restored without breaking another check by round 2
   (evaluation 3); identical L and R traces -> `by_construction` (out of the McNemar counts); exact McNemar on the rest.
9. Recorded-plan stratum: `corpus.py` loader (R6-220) of the accepted MG-286 plans; when the sources are absent the
   stratum is `not_estimable` with the reason; otherwise L and O rates, descriptive, labelled with model and date.
10. Outputs in ctx.out_dir: anytime-curves.json, stop-rules.json, repair-vs-resample.json, traces.jsonl; result keys
   outcome, primary (estimate, interval, p_raw, method, n_units, mde), secondary, secondaries (id, p_raw: L-R, L-G,
   L-S, repair_vs_resample.mcnemar), coverage.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry in the C++ repo check |
| II Offline, deterministic core | pass: no network or process module in the analysis; offline engines; core untouched |
| III Modular engines | pass: no engine change |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: planted traces in research.r6_e29 before the run of record |
| VI Honest quality claims | pass: mechanism result, never a model result; null and contrary recorded |
| VII Provenance, privacy | pass: no credentials; run files repo-relative; recorded plans labelled |

Post-design re-check: unchanged (pass).

## Contracts

[contracts/e29-result.md](contracts/e29-result.md): the result object and the run-folder files.

## Project Structure

```text
scripts/experiments/e29/analysis.py
scripts/experiments/README.md                    # one row
tests/r6/e29/test_e29.py                         # research.r6_e29 (simulation) and research.r6_e29_dry_run (--dry)
tests/r6/experiments.cmake                       # the two tests
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e29/
```

## Assumptions

- O is realised as 12 `single` runs rather than one `best-of-n` run, because the per-check results of each
  realisation are needed for the note-level share and only `single` runs write them to the decision log; the
  realisations, check and selection are the same (lead decision, reversible; deviation note in the analysis).
- `auto log` is read besides `auto run` and `auto curve` (same R6-096 group; deviation note).
- The stop-rule "iteration" is one evaluation record of the loop trace; a repair "round" r is evaluation r + 1.
- Deviation (recorded in the analysis DEVIATIONS and deviations.md): the 48 failed-constraint cases come from the E29
  traces (single realisations failing exactly one note-level check), not from the R6-037 scripted set, because
  `studio auto run` takes no located constraint; the restoration share is reported per round 1..4.

## Known issues

- The run of record needs the evidence build (MG-769) and runs about 24 x 5 x 17 `auto run` calls plus the inspection
  calls; it is started outside ctest.

- Analyze 2026-12-06: 0 CRITICAL; HIGH F1 (failed-constraint case source) fixed as a recorded deviation; MEDIUM F2
  (rounds 1..4) and LOW F3 (round = evaluation + 1) fixed in spec FR-007, plan and T008.

## Divergence note (pre-build)

Open predecessor MG-769 (evidence build). Pass needs the frozen-build run (`run_experiment.py E29 --bin-root
<evidence build>`) and its committed result under results/E-29/.
