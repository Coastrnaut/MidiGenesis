# Contract: `mg_repo_check test-audit`

```text
mg_repo_check test-audit --write   --census CENSUS.tsv [--table tests/test-audit.tsv]
mg_repo_check test-audit --check   --census CENSUS.tsv [--table ...] [--tiers ENTRIES.tsv] [--dispositions FILE]
mg_repo_check test-audit --slowest --census CENSUS.tsv [--table ...] [--limit N]
```

- `--write`: updates the table in place (facts columns, new rows, `not in census` marks); prints
  `test audit: written rows=<n> added=<a> vanished=<v>`.
- `--check`: prints one `DEFECT <kind> <audit_id or test config>` line per defect, then
  `test audit: OK rows=<n> unsigned=<u>` (exit 0) or `test audit: <k> defects` (exit 1).
- `--slowest`: prints rows in descending `wall_s` (`unknown` last, then by id).
- Exit codes: 0 ok, 1 defects, 2 input error. Reads only the named files; writes only the table with `--write`.
- CTest `governance.test_audit_complete` passes on `test audit: OK`.
