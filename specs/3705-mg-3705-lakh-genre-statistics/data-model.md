# Data Model: MG-3705 Lakh genre statistics

In-memory entities exist only while the command runs; only the Statistics file is written.

## CorpusRow (input, MG-3704 corpus.tsv, MidiGenesis-tmp only)

| Field | Rule |
|---|---|
| path | join key with the table's `file` |
| md5, track | MSD track id joins the label files |
| score | match score (not used beyond the join check) |
| artist_key | read, never recomputed (R4) |
| fold | 0..4, read, never recomputed |

## ScoreRow (input, MG-3703 table, MidiGenesis-tmp only)

| Field | Rule |
|---|---|
| file | entry text = corpus path |
| row_status | `ok` or `error: ...`; not `ok` = `score_failed` |
| scorer_sha256 | equal on every row (`lakh.scorer`) |
| metrics | `<id>` columns, value or empty (unknown); never altered (FR-004) |

## Labels (input)

track id -> T1 label (CD2C), T2 majority and minority flag (CD2); Last.fm tags (tag, val) per track id.

## KeptFile (in memory)

A CorpusRow joined with its `ok` ScoreRow, plus `label` and `tier` (T1 if CD2C; else T2 if CD2 majority; else T3 if
artist majority over corpus files (R6); else unlabelled) and `lastfm_set` (funk, industrial or none; conflict = none and
counted).

State flow of one corpus row: joined -> (`score_failed` | kept) -> labelled (T1 | T2 | T3 | unlabelled).

## Population

| Field | Rule |
|---|---|
| name | R3 naming |
| files | list of KeptFile |
| n, n_artists | counts |
| per metric | Stat (n_known, n_unknown, unknown_share, mode_share, lead_rule, p5..p95, p5_ci..p95_ci) when n >= 100, else counts only |

## GenreBlock

| Field | Rule |
|---|---|
| label | from CD2C file |
| n_by_tierset | {T1, T1+T2, T1+T2+T3} counts of kept files |
| status | `profile` (some tier set >= 200), `descriptive` (max 100-199), `count_only` (< 100) |
| tier | smallest reaching 200 (profile) or 100 (descriptive); null for count_only |
| thin | status != profile |
| stats | Population over the tier set (not for count_only) |
| t1_only | Population over T1 when tier != T1 and n_T1 >= 100 |
| eligible | status == profile (MG-3706 name) |
| quantile_rule, computed_utc | `hyndman_fan_7`; the `--computed-utc` argument |
| rotations | eligible only: 5 Rotation (rotation r holds out fold r) |
| spearman | eligible only: metric pair "a|b" (a < b) -> rho over rotation 0 fit files, null under 100 joint known |
| lead_median_pitch_p50 | eligible only: P50 of corpus `lead_median_pitch` over rotation 0 fit files, null if absent |
| expected_tier | the lead's expectation (Rock, Pop, Country T1; Electronic, RnB T1+T2; Metal descriptive), for SC-005 |

## Rotation

rotation = held_out_fold = r, fit_folds (the other four), n_fit, heldout_n, fit statistics (Population over the other four folds, CIs), and per metric `heldout_below_p5`,
`heldout_above_p95` counts; `fit_too_small: true` and counts only when n_fit < 100. Per metric Stat fields: n_known, n_unknown, unknown_share,
mode_share, lead_rule, p5..p95, p5_ci..p95_ci (MG-3706 names), plus heldout_known.

## StatisticsFile

See contracts/lakh-genre-statistics-file.md. Versioned by file name (`-v1`) and `schema_version`; never rewritten after
it is recorded (FR-024).
