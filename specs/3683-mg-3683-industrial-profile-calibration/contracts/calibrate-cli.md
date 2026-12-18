# Contract: `studio chart calibrate`

```
studio chart calibrate <list.tsv> --out-dir DIR --split-seed N [--exclude T,T,...] [--format FORMAT.md]
                       [--dialect industrial] [--base industrial] [--overwrite] [--json]
```

- list.tsv: `title<TAB>chart path` per line (three-digit titles, no header; `#` lines ignored); relative paths are
  resolved against the list's folder.
- Writes DIR/industrial-v2.json (mg.weight_profile/1), DIR/split.tsv, DIR/report.json (mg.profile_calibration/1).
  The result object is the report.
- Errors: `studio.usage.chart` (2) for missing list, out-dir or split seed, a dialect or base other than industrial;
  `studio.io.chart` (3) for an unreadable list or chart; `studio.parse.chart` (4) for a malformed list (bad title,
  duplicate title, missing path) or a chart that does not parse (the title is named); `studio.output.exists` (7) when an
  output exists without --overwrite; `studio.refused.chart.holdout_path` (7) for a holdout path.
- Offline; reads only the listed files; identical inputs give identical bytes.
