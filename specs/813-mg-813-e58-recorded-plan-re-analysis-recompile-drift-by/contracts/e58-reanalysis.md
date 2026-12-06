# Contract: E58 analysis result

- `analyze(ctx)` returns {outcome, reason?, primary?, secondary, coverage}; outcome in support, contrary, not_estimable.
- primary: metric, estimate (unexplained count), mismatches, by_cause {a, b}, n_units, mde "not_applicable: ...".
- secondary: mismatches, by_cause, not_testable {c, d}, drift, excluded, constructs, funnel, variance_metrics, seeds, note.
- Files under ctx.out_dir: drift-causes.json, constructs.json, funnel.json, variance.json.
- Studio calls (release, JSON): `snapshot --input --seed --out --overwrite`, `metrics --mgl --seeds`,
  `adherence --plan --score`. No p, no interval.
