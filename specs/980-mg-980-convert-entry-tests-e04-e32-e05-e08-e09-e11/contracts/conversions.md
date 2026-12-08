# Contract: per-entry conversions (MG-980)

Common to every entry: subject `mg_evidence entry describe|analyze|step --entry Exx` (subprocess), the runner
`scripts/experiments/run_experiment.py` for the dry-run part (subprocess, T4), and `tests/r6/eNN/residual_eNN.py`.
Every entry carries the O10 group (cases `o10-unlisted`, `o10-hash`, `o10-other-run`, `o10-missing`, `o10-no-listing`,
`o10-extra-call`, `o10-reordered-call`: exit 7 with `recorded.unlisted|hash_mismatch|other_run|missing|no_manifest` in
MG-909 order, call-log difference for the last two), the condition-10 group (one planted missing required key: exit 5
`entry.validation.missing_key` naming key and file) and the determinism check (two runs, byte-identical run files).
Old assertion counts (rule of spec FR-003) are the floor of each map.

## E04 (`research.r6_e04`, 24 assertions, all `exact` under T3; timeout 600 s)

| Old scenario (test line) | New case | Class |
|---|---|---|
| `run(noisy=("main-05","main-06"))` (144) | `base-noisy` real-shaped plant/detect/screen replies on D songs, two noisy songs | D |
| `run()` (159) | `base` | D |
| `miss=("ornament",)` (163), `miss=(ornament, fragment, augment)` (167) | `miss-ornament`, `miss-three` (detector replies planted as misses) | P |
| `catalog=("lab plant","screen")` (170) | `catalog-no-detect` (planted `--help` without `lab detect`) | P |
| `related_flag=True` (173) | `related-flag` | P |
| `crash=("main-04-augment-L3",)` (180) | `crash-plant` (MG-975 stand-in through the runner for the record; recorded exit for the analysis) | P |
| `neg_flag=0.3` (192) | `neg-flag` | P |
| `mg286_plans` lambda (190-193) | `mg286-corpus` (planted `corpus read` listing of D genre plans) | P |
| overrides (208, 220) | `overrides/small.json` (BRIEFS, USE_TRANSFORMS, LEVELS), `overrides/resamples.json` | override |
| dry run (227) | runner subprocess on a planted root; skip reason unchanged without `midigenesis_ws` | D |

Groups: primary and sensitivity (the 2 refused plantings excluded from the primary, counted as misses in the sensitivity),
**C36** (refused plantings listed by song; secondary per-song recall over 672; primary byte-identical to the pre-C36
result; planted refusal in both places), AUC (residual oracle via stats.py), calibration threshold, not_estimable without
`lab detect`, crash exclusion (671 cases, unit listed), no network or process module in the analysis (an exact copy: the C++ check parses the import lines of the
retained `scripts/experiments/e04/analysis.py` text as a file, no import, with the same module set; when MG-960..965
removes that file the row moves to the entry's C++ source allow-list check).

## E32 (`research.r6_e32`, 37 assertions; timeout 600 s; no dry run)

| Old scenario | New case | Class |
|---|---|---|
| `cat=catalog(drop)` per route item (226) | `route-missing-<item>`: `--stage route` gives `not_run "route_missing: ..."` naming every missing item | P |
| `no_fixture=True` (230) | `no-fixture` (pairs fixture absent) | P |
| `pos_support` (241), fold scores (276, 287), `only_fold_a` (290) | `support`, `fold-scores`, `only-fold-a` | S |
| scorer lambdas (281, 284) | `falsifier-rerhythm`, `falsifier-transplant` | P |
| `crash`, `refuse`, `unmeasured` (299) | `crash-refuse-unmeasured` | P |
| `flagged` (315) | `album-flagged` | P |
| RESAMPLES (199) | `overrides/resamples.json` | override |
| M5: planted OverflowError | `overflow` (planted statistic input that overflows): `entry.analysis_error` type `OverflowError`, runner record `not_run "analysis_error: OverflowError"` | P |
| M5: registered overrides | `registered-override`: exit 7 `entry.refused.overrides_registered` | P |
| M5: test-mode override recorded | `override-recorded`: result.json and manifest carry the override | P |
| **C35** | `c35-mixed`: E32 describe declares RAW_TABLE_NOT_REPRESENTABLE with reason; E39 counts E32 `mixed`; `c35-no-reason`: planted manifest without reason -> `not_run`; E32 result.json byte-identical | P |

## E05 (`research.r6_e05`, 22 assertions; timeout 600 s)

| Old scenario | New case | Class |
|---|---|---|
| `run()` (112) | `base`: real-shaped `plan lint`/`plan apply` replies on items from `step items` (S, seeds off every registered list via SEED_SHIFT in test mode) | S |
| `passes=planted` (122), `passes=[bad_note-00, bad_key-03]` (125) | `passes-all`, `passes-two` | P |
| `catalog=("plan apply",)` (128) | `catalog-no-lint` | P |
| `passes, invisible, internal, crash` (130) | `mixed-faults` | P |
| PER_CLASS (151/164) | `overrides/per-class-2.json` | override |
| SEED_SHIFT | `seed-shift-test` (used, written into result.json and manifest), `seed-shift-registered` (exit 7) | P |
| class applying to no song | `class-not-applicable`: exit 5 `entry.validation.class_not_applicable` naming the class | P |
| dry run (166) | runner subprocess; skip reason unchanged | D |

## E08 (`research.r6_e08`, 17 assertions; timeout 600 s; loop entry)

Per-step feeding: the C++ test replays the thin step list's order: `step calibration-scripts`, the recorded calibration
calls, `step history-scripts`, then per history the recorded calls of its steps (import, info, branch_create, step,
accept_show, stop, reopen, readback, head), and `entry analyze` at the end, never all files up front.

| Old scenario | New case | Class |
|---|---|---|
| `run()` (161) | `base-1000` (S scripts, planted all-consistent replies) | S |
| `lose=("h0007","h0500")` (175) | `lose-two` | P |
| `catalog=("info","plan apply")` (179) | `catalog-missing` | P |
| `setup=False` (181) | `no-workspace-import` (runner record without workspace_import) | P |
| `half, refuse, miss` (184) | `partial-writes` | P |
| `script` determinism (147-149) | `step history-scripts` twice, byte-identical; ops within describe OPS; merge only after a draft commit | S |
| T008 bounded real run (202-214) | `real-6`: captured once on D songs (6 histories, 3 calibration; override file), pinned; regenerated only `if(TARGET midigenesis_ws)`; volatile: timing/clock pointers and `environment` | D |

Groups: support with p = 0.99^1000 and rule of three (1e-12), MDE, partial-write secondaries, not-scripted names, kill
points as registered, no resend on recovery (no second accept call after a kill in any history).

## E09 (`research.r6_e09`, 20 assertions; timeout 600 s)

| Old scenario | New case | Class |
|---|---|---|
| `run()` (117), `mode="seed"` (135), `mode="const"` (138) | `brief-varying`, `seed-varying`, `constant` | S |
| `catalog=("metrics",)` (141) | `catalog-no-rank` | P |
| `crash=20261205` (144) | `crash-seed` | P |
| BRIEFS, SEEDS (108) | `overrides/six-seeds.json` | override |
| bounded dry run (79-88, 158) | runner subprocess; skip reason unchanged | D |

Groups: ICC and cluster bootstrap, the `--compile-seed` sequence equals the declared seeds (seed list handling),
RELATED_DROP sensitivity.

## E11 (`research.r6_e11`, 22 assertions; timeout 300 s)

| Old scenario | New case | Class |
|---|---|---|
| `run()` (135, 166) | `census` from the four real `lab-rank-dev-*.json` captures (byte-unchanged) | D |
| `plan_pass="fail"` (146) | `plan-fail` | P |
| `hole=True` (150) | `hole` | P |
| `missing="main-07-a|chebyshev"` (153) | `missing-cell` | P |
| `crash="main-12-b|pareto"` (157) | `crash-cell` | P |
| `rank=False` (161) | `no-rank` | P |
| FIGURES (165-169) | `figures-set` (steps.json `figures` object) | P |
| C29 | `objectives-missing`: missing `objectives` key -> exit 5 | P |
| dry run (186) | runner subprocess; skip reason unchanged | D |

Groups: four rankers over each pool, 48 pools of 32 (`step pools`), discordant pools, the attribute file shared with
C28's test (one file).
