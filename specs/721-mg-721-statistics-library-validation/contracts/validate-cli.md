# Contract: `stats.py validate` and the runner gate (MG-721)

```
python -I scripts/experiments/stats.py validate [--simulate] [--out FILE] [--reference-dir DIR] [--record FILE]
```
- Runs every reference file; with `--simulate` re-runs the full coverage simulation (<= 4 workers) and rewrites the
  record; writes validated_methods.json (default `scripts/experiments/validated_methods.json`).
- Prints one line per id: `<id>: validated (<n> cases)` or `<id>: failed (<first failure>)`, then
  `min_clusters: <k|none>`.
- Exit 0 when the file was written (even with failed ids; the file records them), 2 on usage or I/O error.

Runner (run_experiment.py, confirmatory entries):
- before the analysis (existing): an id in `methods` absent or not `validated` → exit 7,
  `not_run: method_not_validated: <ids>`.
- after the analysis (new): any `stats.CLUSTER_BOOTSTRAPS` count below `min_clusters` (or `cluster_bootstrap_ci`
  row not validated) → exit 7, `not_run: method_not_validated: cluster_bootstrap_ci below <k> clusters`.
