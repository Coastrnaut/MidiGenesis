# Contract: E52 analysis result

`analyze(ctx) -> dict` (runner contract specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md):
- outcome: support | null | contrary | not_estimable (with reason)
- primary: {metric, estimate, interval [lo, hi] (Wilson 95%), interval_bootstrap, p_raw (one-sided exact binomial vs
  0.90), mde (number, accuracy above 0.90), n, k}
- secondaries: [{id: "E52.secondary.mcnemar_contradiction" | "E52.secondary.mcnemar_clear", p_raw, b, c}]
- secondary: {accuracy: {estimator: {class/length: {k, n, accuracy, interval}}}, partial_credit, chord_following,
  kappa, shipped_clear, length_curve, baseline}
- coverage: [{unit, status}]
Files in ctx.out_dir: per-passage.jsonl (one line per passage and estimator).
