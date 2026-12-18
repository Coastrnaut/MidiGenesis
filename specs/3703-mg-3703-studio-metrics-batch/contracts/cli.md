# Contract: `studio metrics batch`

```
studio metrics batch --list LIST --all --out TABLE [--lead-lane-from MAP] [--jobs N] [--overwrite] [--json]
```

Songless. Params (request form): `list` (string), `all` (true, required), `out` (string), `lead_lane_from` (string),
`jobs` (string of digits 1..16), `overwrite` (boolean).

LIST / MAP: UTF-8 text; blank lines and lines starting with `#` skipped; the path is the text before the first tab;
relative paths resolve against the folder of the LIST file. MAP lines: `entry<TAB>track name` or `entry<TAB>#N` (entry as in LIST; `#N` = the track at index N of the song as it
opens, for empty or shared names).

Output TABLE: see data-model.md. Result (stdout JSON in the studio envelope): the summary (schema, rows, scored, failed, metric_count, scorer_sha256,
source_commit, jobs, out, interpretation).

| Exit | Code | When |
|------|------|------|
| 0 | - | table written (rows may have failed) |
| 2 | studio.usage.metrics_batch | missing --list/--out/--all, bad --jobs |
| 3 | studio.io.list, studio.io.output | LIST or MAP unreadable; TABLE cannot be written |
| 5 | studio.validation.list | empty list, duplicate entry, MAP entry not in LIST, entry mapped twice, map line without track |
| 7 | studio.output.exists | TABLE exists without --overwrite |

Interpretation: diagnostic values, not quality judgements. Offline; no provider.
