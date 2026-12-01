# Contract: frame_budget_bench and frame_budget_check.py

```text
frame_budget_bench --out FILE [--frames N=240] [--frames-1m N=24] [--runs R=3] [--cases song160,notes100k,notes1m]
    exit 0 ok, 1 failure (report still written when possible), 2 usage, 3 FILE exists (untouched)
python -I scripts/frame_budget_check.py REPORT [--record | --smoke] | --selftest FIXTURE_DIR
    --record: all 3 cases x 3 gestures x 2 paths, runs = 3, row frames >= 120 (notes1m >= 24), Release
    --smoke: any subset of cases, runs >= 1
    exit 0 "frame_budget_check: OK rows=<n>", 1 violations ("ERROR ..."), 2 unreadable
```

Rejected: missing row, wrong run count, p50 > p95 > max inconsistency, label disagreeing with p95_median_ms (16.7 /
33.0), accelerated row "measured" without gl_renderer, overlay row without overlay batches, personal path text.
