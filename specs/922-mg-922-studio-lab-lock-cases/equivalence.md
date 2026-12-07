# Equivalence log: MG-922 `studio lab lock-cases` and `studio auto log --trace`

Run: 2026-12-07, slot build of `feat/mg-920-923-analysis-outputs` (Release, windows-msvc-ninja). Python 3.12 `-I`,
scripts/experiments unchanged.

## Lock cases (replaces e06 and e60 make_cases)

| mode | class | cases | equal to make_cases() | equal to committed cases.json | cases_sha256 = sha256(json.dumps(cases, sort_keys=True, separators=(",", ":"))) |
|---|---|---|---|---|---|
| e06 | S (fixed seed 20261203, no song read) | 990 | yes | yes | yes |
| e60 | S | 120 | yes | yes | yes |

CPython 3.12 random vectors (string and int seeds, getrandbits, randrange, shuffle) are pinned in core.r7_lock_cases.

## Trace (replaces e29 summary, best_trace, share, auc, first_full, stop_index(("D",)), plan_level, census values)

Inputs (D): a workspace imported from tests/fixtures/mgl/genres/pop.mgl; offline runs loop seed 1, loop seed 2 (stop
max_iterations 3) and single seed 1, budget 12. The unchanged e29 functions on the real `studio auto log` output against
`auto log --trace` and `--census-runs 2,3`.

| field | identical | different |
|---|---|---|
| per run: anytime_auc, first_full, stop_at, plan_ok_at_first, trace shares, note shares, objectives (3 runs x 7) | 21/21 | 0 |
| census (runs with labels, distinct_shares, seed_sensitive) | 1/1 | 0 |

On this plan each run has one evaluation (share 0.8333...), so the real curves are constant: anytime_auc 0.8333...,
first_full null, stop rule D at evaluation 3, as e29 reports a constant curve. The hand-built cases of core.r7_auto_trace
cover rising curves, a better share with a worse objective, ties, padding, the cap of 8 and no evaluation. Real-shaped
inputs (condition 9): cli.r7_auto_trace checks every key the trace reads on the real log.

## Proposed path-map rows

| old path | new command | equivalence evidence |
|---|---|---|
| scripts/experiments/e06/analysis.py `make_cases` | `studio lab lock-cases --mode e06` | this log; core.r7_lock_cases, cli.r7_lock_cases |
| scripts/experiments/e60/analysis.py `make_cases` | `studio lab lock-cases --mode e60` | this log; core.r7_lock_cases, cli.r7_lock_cases |
| scripts/experiments/e29/analysis.py `summary`, `best_trace`, `share`, `auc`, `first_full`, `stop_index` (rule D), `plan_level`, census values in `finish`, label in `failed_constraint_cases` | `studio auto log --project P --run N --trace [--census-runs ...]` | this log; core.r7_auto_trace, cli.r7_auto_trace |
