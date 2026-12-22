# Contract: token-bound additions (MG-3515)

```text
mg_evidence token-bound --check --in USAGE.tsv --prices PRICES.json --ended-lanes LANES.tsv --out REPORT.json [--json]
                        [--expect-calls N] [--summary-out SUMMARY.json]
```

- `--expect-calls N` != rows → exit 7, code token_bound.call_count, no file written.
- `--expect-calls` not a decimal integer >= 1 → exit 2, evidence.usage.argument.
- `--summary-out` path with holdout, bin-root, freeze or reserve-build → exit 7, token_bound.forbidden_path, nothing opened.
- Summary written whenever the report is written; exit codes otherwise as MG-1153 (0 pass, 5 fail).
- Without both options: output byte-identical to MG-1153.
