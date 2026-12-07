# Contract: `mg_evidence entry` for E04 (MG-943)

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E04` | mg.entry.describe/1 (RAW_TABLE_NOT_REPRESENTABLE read by the runner) | 0, 2 |
| `entry analyze` | `--entry E04 --run DIR --mode M --root DIR --stage plan` | `{cases[], negatives_by_pair{}, mg286}`, written as plan.json | 0, 2, 3, 5, 7 |
| `entry analyze` | `... [--test-overrides FILE]` (stage full) | E04 result; writes cases.json; envelope exclusions, technical_failures, cluster_bootstraps, inputs_read (labels.json sha256) | 0, 2, 3, 5, 7 |

Describe: RAW_TABLE_NOT_REPRESENTABLE (verbatim), RELATED_SOURCE, RELATED_BY_CONSTRUCTION, SONGS, SEEDS, GENRES,
ALL_SONGS, TRANSFORMS [transpose, re_rhythm, ornament, inner_voice, reharmonise, fragment, augment], DETECTORS [motif,
development, screen], BRIEFS, USE_TRANSFORMS, LEVELS [1, 2, 3, 4] (these three overridable), MU 0.8, D_MDE 0.52,
FOLD_SEED 20261203, RESAMPLES 10000 (overridable); methods cluster_mean_t, wilson, cluster_bootstrap_ci,
auc_mann_whitney, holm; deviations none.

Recorded calls: `--help`; declared `corpus census --root R` and `corpus read --root R --kind cell`; per case `lab plant
--song S --transform T --level L --seed N --out P --labels-out L --overwrite`, `lab detect --song P --detector
motif|development --labels L`, `screen --references R --score P`; per negative the two detects and the screen. Keys:
research.md S7.
