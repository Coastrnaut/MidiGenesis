# Contract: `mg_evidence lakh-stats`

```
mg_evidence lakh-stats --rules RULES.md --corpus corpus.tsv --selection selection.json --table table.tsv
    --cd2c msd_tagtraum_cd2c.cls --cd2 msd_tagtraum_cd2.cls
    [--rest-table rest-table.tsv] [--lastfm lastfm_tags.tsv]
    [--lead-rule NAME] --computed-utc YYYY-MM-DDTHH:MM:SSZ
    --out FILE [--replace]
```

- Every input is a file path given on the command line; nothing is searched for, downloaded or read from the network.
- `--out` is normally `resources/analysis/statistics/lakh-genre-statistics-v1.json` in a checkout; the file is written
  through a temporary file in the same folder and renamed into place only after every check passed.
- No input path, file name, MD5, track id or artist key is written to the output or to stdout/stderr messages beyond the
  argument name that failed (for example `--cd2c: unreadable`).
- stdout on success: one JSON line `{"schema":"mg.lakh.genre_statistics.summary.v1","out_sha256":…,"genres":…,
  "profile":…,"descriptive":…,"count_only":…,"kept":…,"score_failed":…}`.

| Exit | Code | When |
|------|------|------|
| 0 | - | file written |
| 2 | lakh.usage | missing or unknown argument; `--computed-utc` not in `YYYY-MM-DDTHH:MM:SSZ` form |
| 3 | lakh.io | an input unreadable; output folder not writable |
| 5 | lakh.rules | rules file sha256 is neither `4478ee85…0c412d1c91` nor `6acc66cb…c9b84b62bb` (amendment 1) nor a later amendment's value |
| 5 | lakh.columns | a required column is missing in corpus.tsv or a table; selection.json is not `mg.lakh.selection.v1` |
| 5 | lakh.join | corpus.tsv and the stage 1 table do not hold the same set of files; duplicate path in either |
| 5 | lakh.scorer | `scorer_sha256` differs between table rows (or between stage 1 and stage 2) |
| 5 | lakh.fold | a fold outside 0..4, an empty artist key, or two corpus rows of one artist key with different folds |
| 7 | lakh.output_exists | `--out` exists without `--replace` |

Interpretation stated in the file: distributions of MIDI metrics over human-written transcriptions; not a measure of
quality.
