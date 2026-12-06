# Contract: E50 analysis result

`analyze(ctx) -> dict` (runner contract specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md):
- outcome: support | null | contrary | not_estimable (reason, coverage)
- primary: metric, estimate (mean code-level C-B), interval [lo, hi] (cluster_bootstrap_ci), interval_method,
  p_raw (one-sided, cluster_mean_t p_greater or sign_test), test, sided "greater", mde 0.51, mde_unit, n (codes)
- secondaries: list of {id: "E50.d_minus_c" | "E50.b_minus_a", estimate, interval, p_raw, test}
- secondary: {by_arm, by_stage, per_code (file), new_error_rate, collateral_proxy, mcnemar, repairer_pin, item_set,
  reachable_codes, dropped, not_seedable}
Files in ctx.out_dir: items/ (item texts), items.json, per-code.json.
