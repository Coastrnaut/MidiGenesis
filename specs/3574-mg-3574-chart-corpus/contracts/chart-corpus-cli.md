# Contract: studio chart manifest / studio chart corpus

```
studio chart manifest <industrial|funk> <delivered-dir> <replies-dir> --out <manifest.tsv> [--status <status.tsv>] [--overwrite] [--json]
studio chart corpus <manifest.tsv> [<manifest.tsv> ...] --out <table.tsv> [--overwrite] [--json]
```

- Manifest columns: `id dialect raw_reply effective_source delivered_midi raw_from build_date build_date_from` (absolute paths, tab separated, LF). Result `mg.chart.manifest/1`: rows, skipped [{folder, reason}].
- Corpus table: MG-3572 columns, then `raw_from raw_first_pass raw_first_pass_cause build_date_from`. Result `mg.chart.corpus/1`: totals {industrial, funk, all} each {songs, matched, mismatched, failed, raw_first_pass_yes, build_date_from {status, delivered, none}}; outcome `match` | `mismatch`; exit 0 for a verdict.
- Errors: `studio.usage.chart` (2), `studio.io.chart` (3, unreadable folder or manifest), `studio.parse.chart` (4, malformed manifest with its line), `studio.refused.chart.holdout_path` (7), `studio.output.exists` (7).
- Reads only; writes only `--out`; no network or AI.
