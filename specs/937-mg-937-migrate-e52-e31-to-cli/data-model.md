# Data model: E52 and E31 migration (MG-937)

## steps.json (`mg.entry.steps/1`)

| field | E52 | E31 |
|---|---|---|
| context | split, problem (no_theory_key_command), fallback_active | seeds_used, fallback_active, bin_release (bool), problem |
| units | passages {id, source, notes, label} in old order with `reference` {key, tied_keys} or {refused} | cells {album, seed, related} in brief x seed order |
| calls | {call, step help, fixtures, key_batch, estimator; status; exit} | {call, unit, arm, step import, auto_album, auto_log, export, create, add_track, arc, relations, duplicates, links; status; exit} |

## Step outputs

- E52 `steps/passages.json`: [{id, source, notes, label}] after LIMIT, old order; `fixtures` output listing (test split).
- E31 `steps/briefs.json`: [{id, songs, related, album, plans}]; files `ID-A.json`, `ID-B.json`, `ID-C.json`, `base.mgl`.

## Recorded keys read

- E52: `--help` `result.commands[].id`; batch rows `id`, `exit`, `key.tonic`, `key.mode`, `tied`, `tied_keys[]`;
  `error.code`; fixtures listing `files[].name`, `group`, `sha256`.
- E31: `auto album` `result.checks[-1].items`, `outcome`, `evaluations`, `log_run`, `track_branches`; `auto log`
  `result.records[].step.kind|evaluation.sequence_percentile`; `album arc` `result.arc.percentile`; `album relations`
  `result.pairs[].key|tempo.outcome`; `album duplicates` `result.report.pairs[].verdict`; `album links`
  `result.rate_over_chance`, `contour_over_chance`; `error.code`.

## Run files

- E52: per-passage.jsonl (sorted keys, one line per passage), result.json.
- E31: albums.json (indent 1), conformance.json (indent 1, sorted), orders.json (indent 1), raw.json (mg.multiverse.raw/1),
  result.json.

## Outcome transitions

- E52: no theory key -> not_estimable; group mismatch -> not_estimable; no scored primary -> not_estimable; Wilson upper
  < 0.90 or chord-following upper > FOLLOW_BAR -> contrary; p < 0.05 and accuracy > 0.90 -> support; else null.
- E31: no release binaries -> not_estimable; auto album unknown -> not_estimable; no link value -> not_estimable
  (blocker); n_units < unrelated briefs -> not_estimable (incomplete); p < 0.05 and estimate > 0 -> support; estimate <
  0 and upper < 0 -> contrary; else null.

## Constants

- E52: ESTIMATORS (5), LOCAL, SPLIT test, PRIMARY_CLASS K1, PRIMARY_BARS 8, BAR_P0 0.90, ALPHA 0.05, POWER 0.80,
  FOLLOW_BAR 0.10, CREDIT, RESAMPLES 10000, BOOT_SEED 20261203, LIMIT null, RAW_TABLE_NOT_REPRESENTABLE; overridable
  SPLIT, LIMIT, PRIMARY_BARS, RESAMPLES, FOLLOW_BAR.
- E31: SONGS, SONG_IDS, ALBUMS 24, TRACKS 6, SEEDS_USED 3, RELATED, RELATED_SOURCE, ARMS, DIVERSITY_MARGIN 0.05,
  BLOCKER, LIMITATION, DEVIATIONS; overridable ALBUMS, SEEDS_USED.
