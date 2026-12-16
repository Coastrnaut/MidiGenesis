# Contract: `studio chart parity`

```
studio chart parity <manifest.tsv> --out <table.tsv> [--overwrite] [--json]
```

- Manifest header: `id	dialect	raw_reply	effective_source	delivered_midi[	build_date]`.
- Table header: `id	dialect	raw_reply_sha256	effective_source_sha256	delivered_midi_sha256	rebuilt_canonical_sha256	delivered_canonical_sha256	raw_bytes_equal	match	first_difference	cause`.
- Result (`--json` envelope `result`): `{"schema": "mg.chart.parity/1", "outcome": "match"|"mismatch", "rows": N, "matched": a, "mismatched": b, "failed": c, "table": "<path>", "canon": "mid-canon/1"}`.
- Exit codes: 0 (verdict in outcome), 2 usage (no manifest, no `--out`, extra words), 3 manifest unreadable, 4 manifest malformed (line named), 7 holdout path or existing `--out` without `--overwrite`.
- Diagnostics: `studio.usage.chart`, `studio.io.chart`, `studio.parse.chart`, `studio.refused.chart.holdout_path`, `studio.refused.chart.exists`.
- Offline, read-only except the table file.
