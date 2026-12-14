# Round 6 validity summary

Written by `python -I scripts/experiments/evidence.py validity write` (MG-807) from the E41, E43 and E44 results read through the results registry; the metric cards in metric-cards/ are rendered from the same card-results files. Do not edit. Null, contrary and not-estimable results are listed like supporting ones; metric values are diagnostic, not quality.

Counts: failing 8, redundant 0, undetermined 0, untested 771.

## Entries

| entry | state | outcome | card-results file | reason |
|---|---|---|---|---|
| E41 | folded | contrary, exploratory RC1 result (owner 2026-12-09; not confirmatory evidence) | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | - |
| E43 | not run | - | - | - |
| E44 | not run | - | - | - |

## Failing relations and unsupported validity results

| metric | field | verdict | card-results file | source result |
|---|---|---|---|---|
| `melody.phrase_development` | relation time_shift:bars | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | `docs/lab/engineering/rounds/round6/results/E-41/result.json` |
| `rhythm.accent_alignment` | relation velocity_scale | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | `docs/lab/engineering/rounds/round6/results/E-41/result.json` |
| `expression.dynamic_arc_fit` | relation velocity_scale | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | `docs/lab/engineering/rounds/round6/results/E-41/result.json` |
| `rhythm.metric_accent_alignment` | relation velocity_scale | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | `docs/lab/engineering/rounds/round6/results/E-41/result.json` |
| `groove.accent_agreement` | relation velocity_scale | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | `docs/lab/engineering/rounds/round6/results/E-41/result.json` |
| `expressive.velocity_contour_correlation` | relation velocity_scale | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | `docs/lab/engineering/rounds/round6/results/E-41/result.json` |
| `expressive.accent_consistency` | relation velocity_scale | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | `docs/lab/engineering/rounds/round6/results/E-41/result.json` |
| `seam.density_step` | relation time_shift:bars | fails | `docs/lab/engineering/rounds/round6/results/validity/E-41.json` | `docs/lab/engineering/rounds/round6/results/E-41/result.json` |

## Undetermined results

| metric | field | verdict | card-results file | source result |
|---|---|---|---|---|
| - | - | - | - | - |

## Redundancy clusters

| cluster | metrics | card-results file | source result |
|---|---|---|---|
| - | - | - | - |

## Untested fields

| field | untested |
|---|---|
| relations | 372 |
| known groups | 133 |
| monotonicity | 133 |
| redundancy | 133 |

## Effective number of metrics (E44)

not run.
