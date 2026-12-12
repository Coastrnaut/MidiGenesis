# Contract: `mg_repo_check size-report`

```text
mg_repo_check size-report [--root DIR] [--out FILE] [--previous FILE] [--commit SHA] [--write]
```

- `--out` defaults to `<build>/reports/size-report.md`; `--previous` defaults to the committed copy; `--write` writes
  the committed copy instead.
- Exit 0 whenever the report is written; 2 only when it cannot be written or an option is bad. Never 1 for size.
- No wording such as "limit", "threshold", "too long" or "exceeds" in the output.
- CTests: `governance.size_report` (real tree) and `governance.size_report_fixtures` (fixture trees: 81-line function,
  known totals, shrunk function with a previous report, 10,000-line function), each compared with an expected report.
