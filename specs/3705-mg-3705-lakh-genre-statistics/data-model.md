# Data Model: MG-3705 Lakh genre statistics

In-memory entities exist only while the command runs; only the Statistics file is written.

## ScoreRow (input, MidiGenesis-tmp only)

| Field | Type | Rule |
|---|---|---|
| md5 | 32 lowercase hex | unique key (contracts/lakh-score-table.md) |
| scorer_sha | string | equal on every row |
| facts | parsed (0/1), duration_s, pitched_tracks, drum_track (0/1), share_4_4 | empty = missing (`facts_missing`) |
| metrics | map metric id -> double or unknown | empty cell = unknown; never altered (FR-004) |

## TrackInfo (input)

track id -> artist name (unique_tracks), T1 label (CD2C), T2 majority and minority flag (CD2), mismatch flag, Last.fm
tags (tag, val) list.

## KeptFile (in memory)

| Field | Derivation |
|---|---|
| md5, track | R5 steps 1-2 |
| artist_key | R4 |
| fold | 0..4, R4 |
| label, tier | T1 if CD2C label; else T2 if CD2 majority; else T3 if artist majority (R6); else unlabelled |
| lastfm_set | funk, industrial or none (FR-020; conflict = none and counted) |
| metrics | from ScoreRow |

State flow of one score row: `read` -> (`match_score` | assigned) -> (`duplicate_track` | representative) ->
(`msd_mismatch` | eligible for labels) -> (`parse` | `duration` | `pitched_tracks` | `drum_track` | `metre` |
`facts_missing` | kept). A row whose md5 is absent from match_scores.json is counted `not_matched` (only possible when
MG-3704 scored files outside LMD-matched).

## Population

| Field | Rule |
|---|---|
| name | R3 naming |
| files | list of KeptFile |
| n, n_artists | counts |
| per metric | n_known, n_unknown, q (P5..P95) and ci (low, high per quantile) when n >= 100, else counts only |

## GenreBlock

| Field | Rule |
|---|---|
| label | from CD2C file |
| n_by_tierset | {T1, T1+T2, T1+T2+T3} counts of kept files |
| status | `profile` (some tier set >= 200), `descriptive` (max 100-199), `count_only` (< 100) |
| tierset | smallest reaching 200 (profile) or 100 (descriptive); null for count_only |
| thin | status != profile |
| stats | Population over the tier set (not for count_only) |
| t1_only | Population over T1 when tierset != T1 and n_T1 >= 100 |
| folds | profile only: 5 FoldRow |
| expected_tierset | the lead's expectation (Rock, Pop, Country T1; Electronic, RnB T1+T2; Metal descriptive), for SC-005 |

## FoldRow

k, heldout_n, fit_n, fit statistics (Population over the other four folds, CIs), and per metric `heldout_below_p5`,
`heldout_above_p95` counts; `fit_too_small: true` and counts only when fit_n < 100.

## StatisticsFile

See contracts/lakh-genre-statistics-file.md. Versioned by file name (`-v1`) and `schema_version`; never rewritten after
it is recorded (FR-024).
