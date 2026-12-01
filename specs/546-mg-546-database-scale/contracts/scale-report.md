# Contract: workspace_scale_bench and workspace_scale_check.py

```text
workspace_scale_bench --out FILE [--sizes 1000,5000] [--samples N=100]
    parent: one child per size, then EXPLAIN on the largest; exit 0 ok, 1 a check failed (report written), 2 usage, 3 FILE exists
workspace_scale_bench run SIZE SAMPLES                    child: prints one RESULT {json}
python -I scripts/workspace_scale_check.py REPORT [--record | --smoke] | --selftest FIXTURE_DIR
    --record: sizes 1000 and 5000, Release; exit 0 "workspace_scale_check: OK sizes=<n> plans=<m>", 1 violations, 2 unreadable
```

Rejected: any plan with indexed=false; pruning identical=false or versions_verified != revisions; counts not matching
the build formula; wal_after_truncate_bytes != 0; memory_ratio_ok disagreeing with memory_ratio; personal paths.
