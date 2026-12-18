# Contract: `mg_evidence lakh-stats`

(Amendment 001: one combined corpus; see amendments/001.md. Amendment 002: artist concentration, genre fields
`top3_artist_share`, `concentration` and `single_source_dominated`; see amendments/002.md.)

```
mg_evidence lakh-stats --rules RULES.md --corpus combined_corpus.tsv
    (--selection selection.json --table table.tsv)...        one pair per source: lakh (MG-3704), giga (MG-3709)
    --cd2c msd_tagtraum_cd2c.cls --cd2 msd_tagtraum_cd2.cls [--lastfm lastfm_tags.tsv] [--artist-keys artist_keys.tsv]
    [--lead-rule NAME] --computed-utc YYYY-MM-DDTHH:MM:SSZ [--jobs N]
    --out FILE [--replace]
```

- Every input is a file path given on the command line. Nothing is searched for, downloaded or read from the network.
- `--out` is normally `resources/analysis/statistics/genre-statistics.json` in a checkout. The file is written
  through a temporary file in the same folder and renamed into place only after every check has passed.
- No input path, file name, MD5, sha256, track id or artist key is written to the output. Messages on stdout and
  stderr name only the argument or input that failed (for example `--cd2c: unreadable`).
- stdout on success: one JSON line `{"schema":"mg.lakh.genre_statistics.summary.v1","out_sha256":…,"genres":…,
  "profile":…,"descriptive":…,"count_only":…,"kept":…,"score_failed":…}`.

| Exit | Code | When |
|------|------|------|
| 0 | - | The file is written. |
| 2 | lakh.usage | An argument is missing or unknown. `--selection` and `--table` are given a different number of times. More than two sources are given. `--computed-utc` is not in `YYYY-MM-DDTHH:MM:SSZ` form. |
| 3 | lakh.io | An input is unreadable, or the output folder is not writable. |
| 5 | lakh.rules | The rules file's pinned part does not hash to `c9cba21e…edc3209f4a`. |
| 5 | lakh.columns | A required column is missing. A selection is not `mg.lakh.selection.v1` or `mg.giga.selection.v1`. A source is neither lakh nor giga. A giga row has no G1/G2/G3 tier or no genre. A metric cell is not a number. The metric columns differ between the sources. |
| 5 | lakh.join | A path or file sha256 repeats in the corpus. A corpus row has no table row. A source kind is given twice, or the lakh source is missing. Corpus rows exist for a source that has no selection and table. A file sha256 appears twice. |
| 5 | lakh.scorer | `scorer_sha256` differs between the selected rows of a table, or between the sources. |
| 5 | lakh.fold | A fold is outside 0..4. An artist key or artist group is empty. One artist key or one artist group has two folds. One key is in two groups. |
| 7 | lakh.output_exists | `--out` exists and `--replace` is not given. |

The file states its interpretation: distributions of MIDI metrics over human-written transcriptions of known released
songs. It is not a measure of quality.
