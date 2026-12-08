# Contract: `mg_evidence entry` for E04 (MG-943)

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E04` | mg.entry.describe/1 (RAW_TABLE_NOT_REPRESENTABLE read by the runner) | 0, 2 |
| `entry analyze` | `--entry E04 --run DIR --mode M --root DIR --stage catalog` | `{stop, check}` (the old not_estimable result and check line, or stop null) | 0, 2, 3, 5, 7 |
| `entry analyze` | `--entry E04 --run DIR --mode M --root DIR --stage plan` | `{groups[{song, transform, song_file, cases[{id, level, seed}], negatives[{id, source, against, file, related}]}], mg286}`, written as plan.json | 0, 2, 3, 5, 7 |
| `entry analyze` | `... [--test-overrides FILE]` (stage full) | E04 result; writes cases.json; envelope exclusions, cluster_bootstraps, stats_calls (inputs_read not added: labels.json is read only from the run folder, decision in docs/lab/engineering/rounds/round7/equivalence/e04.md) | 0, 2, 3, 5, 7 |

Describe: RAW_TABLE_NOT_REPRESENTABLE (verbatim), RELATED_SOURCE, RELATED_BY_CONSTRUCTION, SONGS, SEEDS, GENRES,
ALL_SONGS, TRANSFORMS [transpose, re_rhythm, ornament, inner_voice, reharmonise, fragment, augment], DETECTORS [motif,
development, screen], BRIEFS, USE_TRANSFORMS, LEVELS [1, 2, 3, 4] (these three overridable), MU 0.8, D_MDE 0.52,
FOLD_SEED 20261203, RESAMPLES 10000 (overridable); methods cluster_mean_t, wilson, cluster_bootstrap_ci,
auc_mann_whitney, holm; deviations none.

Recorded calls: `--help`; when steps.json `mg286_missing` (the step list's corpus.missing_local_sources, as E29/E57) is empty, the declared `corpus read --root R` (all kinds; implementation note 2026-12-07: census names only the first missing path, so it is not used); per case `lab plant
--song S --transform T --level L --seed N --out P --labels-out L --overwrite`, `lab detect --song P --detector
motif|development --labels L`, `screen --references R --score P`; per negative the two detects and the screen. Keys:
research.md S7.
