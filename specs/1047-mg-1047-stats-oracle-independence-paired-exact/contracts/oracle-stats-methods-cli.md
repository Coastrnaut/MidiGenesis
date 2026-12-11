# Contract: mg_oracle_stats_methods command line

```
mg_oracle_stats_methods <method> --in CASES.json [--plant ties-ordinal]
mg_oracle_stats_methods <method> --check GOLDENS.json [--plant ties-ordinal]
mg_oracle_stats_methods --list
```

- `--in`: prints one canonical JSON object `{"method": id, "results": [{"name": ..., <fields>}...]}` (keys sorted,
  numbers in shortest round-trip form, `null` for undefined values plus a `reason` string) and exits 0.
- `--check`: computes every case and compares with `expect` under `tol`; prints `case <name>: ok` or
  `case <name>: MISMATCH <field> expected <x> got <y> (<tol>)` per case and a last line
  `oracle stats methods check: <passed>/<total> cases`; exit 0 when all pass, 1 otherwise.
- `--plant ties-ordinal`: test-only defect switch (ordinal ranks for ties); accepted only with Wilcoxon, sign test and
  HL; any other method exits 2.
- `--list`: prints the eleven method ids (FR-003), one per line.
- Exit codes: 0 ok, 1 check mismatch or internal error, 2 usage (unknown method or option), 3 input/output (file
  missing or not JSON), 5 validation (`oracle stats methods: <case>: <field>: <reason>` on standard error).
- No network, no clock, no randomness, no environment variables read.
