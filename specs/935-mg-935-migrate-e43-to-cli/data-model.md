# Data model: E43 migration (MG-935)

## steps.json (`mg.entry.steps/1`, written by the step list; shared shape D2)

| field | type | rule |
|---|---|---|
| schema, run_id, entry | string | `mg.entry.steps/1`; run id equals the listing's (else `recorded.other_run`); `E43` |
| context | object | `seeds`, `fallback_active`, `mode` (registered, dry, mock), `holdout_problem` (string or null) |
| units | array | {stratum H or M, song (file stem)} in run order |
| calls | array | {call (MG-909 number or null when not made), stratum, song, seed, status ok, excluded or refused} |

## Recorded levels result

The `validity levels` envelope per (song, seed): `result.levels`, `result.pieces[]` (`construct`, `level`, `status`,
`piece_sha256`, `label.output_sha256`, `label.eligible`, `label.planted`) and `result.song` (construct -> metric ->
values per level). These are the keys of the condition 9 key-presence test.

## Song record (in memory; `levels::SongRecord`)

status, raw (construct -> metric -> level -> values per seed), hashes, eligible, planted, dropped constructs.

## Run files written by `entry analyze`

| file | content |
|---|---|
| levels-manifest-h.json | `midigenesis.r6.construct_levels.v1` of the ok H songs |
| songs.json | H song rows then M song rows |
| metrics.json | H metric rows, then M metric rows only when the level set matches |
| raw.json | C13 table, run of record only |
| result.json | outcome, primary (when estimable), secondary, coverage, reason |

## Outcome transitions

holdout problem -> not_estimable (no other file); control holds -> not_estimable (void); fewer than 2 song values ->
not_estimable; else p < 0.05 and shift > 0 -> support; p_less < 0.05 and shift < 0 -> contrary; else null.

## Constants description (`mg.entry.describe/1`)

entry E43; constants SEEDS, LEVELS, CONSTRUCTS (null, overridable), MAX_SONGS (null, overridable), THRESHOLD 0.8,
RESAMPLES 10000 (overridable), MAIN_SONGS, LEVELS_MANIFEST, LEVELS_FROZEN, CONTROLS, CONSTRUCT_MAP, REDTEAM; SEEDS
overridable; methods; deviations (three method notes verbatim).
