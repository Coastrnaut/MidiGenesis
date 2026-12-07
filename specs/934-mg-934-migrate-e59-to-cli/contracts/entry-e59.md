# Contract: `mg_evidence entry` for E59 (MG-934)

Shared shape: MG-930 contracts/entry-e02.md.

| command | arguments | output |
|---|---|---|
| `entry describe` | `--entry E59` | constants: SONGS, SONG_DIR, SEEDS (20261203, 20261204, 20261205), GENERATORS, RESAMPLES 10000, BOOT_SEED 20261203, NULL_AUC 0.75, MDE_AUC 0.90, PPQ 480, SCALE, DIRECTED, HEADLINE, PLANNED_PROMPTS 30, RAW_TABLE_NOT_REPRESENTABLE; deviations D1-D8; methods auc_mann_whitney, percentile_bootstrap (each sample resampled), cluster_bootstrap, permutation (not computed, D4), holm (input) |
| `entry analyze` | `--entry E59 --run DIR [--test-overrides FILE]` | result (envelope also carries `cluster_bootstraps`) |

Overridable (test mode only): SONGS, SEEDS. Refusal and exit codes as MG-930. Result not_estimable reasons: songs and
controls not observed (count), no composite in the studio analysis (count, D2).

## Keys read (condition 9)
snapshot: exit and the written file; lab control: `result.sha256`, `result.out`, `result.notes`, `result.shape.tempo_usec|
metre|quarters`; analyze: `result.report.metrics[].id|value`, `result.composite.score`; metrics card:
`result.cards[].id|kind`.

## Required and optional keys (amendment 2026-12-07, research condition 10)
All keys above are required (written on every emitter path; citations in
docs/lab/engineering/rounds/round7/equivalence/e59.md); none is optional. The analyze argv carries `--composite`
(research ruling 2026-12-07, deviation D9) and the composite is read only from `result.composite.score`.
