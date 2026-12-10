# Contract: MG-1009 commands

## `cmake -P tests/governance/r8/baseline_repeatable.cmake`

```
cmake -DMODE=record -DCLI=<midigenesis> -DORACLE=<mg_oracle_smf> -DOUT=<dir> -P baseline_repeatable.cmake
cmake -DMODE=compare -DA=<record.tsv> -DB=<record.tsv> -DOUT=<dir> -P baseline_repeatable.cmake
cmake -DMODE=test -DCLI=... -DORACLE=... -DOUT=<dir> -DSOURCE=<repo> -P baseline_repeatable.cmake   # CTest driver
```

- record: exit 0 when every case is `match`; 1 when any case is `mismatch` or `failed`; 2 for missing inputs or a tool
  without `--version --json` output. Prints `repeatable baseline: OK cases=5 build=<engineVersion>` or
  `repeatable baseline: DEFECTS n`.
- compare: exit 0 identical cases; 1 for `different build: not compared` or any `mismatch`; 2 for unreadable records.
- test: record, then compare the record with itself (exit 0), with a planted different-build copy (refused), and with a
  planted copy with one event hash changed (mismatch on that case only).

## `mg_repo_check timing-summary`

```
mg_repo_check timing-summary --manifest FILE... --out DIR
mg_repo_check timing-summary --baseline FILE... --candidate FILE... --out DIR
mg_repo_check timing-summary --self-test
```

- Exit 0: summary written (and, comparing, every group compared). Exit 1: a refused comparison, so a caller can
  never read a refusal as a pass (the summaries are still written).
- Exit 2: invalid JSON, wrong schema, missing field, duplicate file, missing option.
- Stdout: `timing summary: OK groups=G included=I excluded=E` and, comparing, one line per group
  (`compare <kind> <step>: baseline=<m> candidate=<m> ratio=<r> [insufficient samples]`) or
  `refused: <field> differs (<a> vs <b>)`.

## `mg_repo_check coverage-denominator`

```
mg_repo_check coverage-denominator --catalog FILE --config C --platform P --junit FILE [--mutations FILE] --out DIR
mg_repo_check coverage-denominator --self-test
```

- Exit 0: counts written, no defect. Exit 1: uncatalogued test, unknown mutation killer, duplicate result. Exit 2:
  input errors (schema, unreadable XML, no catalog rows for the config/platform).
- Stdout: `coverage denominator: OK registered=R passed=.. failed=.. skipped=.. not_run=.. critical=C` or
  `coverage denominator: DEFECTS n`, then `deferred: branch coverage and planted-fault runs (F24)`.
