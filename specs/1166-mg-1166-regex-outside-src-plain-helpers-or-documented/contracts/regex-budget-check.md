# Contract: `mg_repo_check regex-budget`

```text
mg_repo_check regex-budget [--root DIR] [--base-size N]
```

- Scans src/, tools/, tests/, cmake/ and `docs/lab/eng-support/tools/*.py`; skips listed generated, vendored and frozen
  paths (reported as such) and the 23 registration paths.
- Reports: uses outside the allowlist, allowlist size against its recorded size, entries missing comment or example,
  docs/lab readers without a row.
- Exit 0 / 1 / 2 (bad option or unreadable allowlist).
- CTests: `governance.regex_budget` (real tree) and `governance.regex_budget_negative` (planted: new use, grown list,
  missing comment, missing example, pattern text inside test data which passes).
