# Contract: E63 result (result.json via the runner)

- `outcome`: support | null | contrary | not_estimable (FR-005); `reason` when not support.
- `primary`: metric, estimate (held-out minus tuning), interval (two-sided 95%), lower_one_sided_95, margin -0.15,
  p_raw (one-sided bootstrap, difference at or below the margin), method (percentile_bootstrap_ci), n_units
  (held-out), n_tuning, mde, mde_unit, rates, grammar.
- `secondary`: derangement {n, p_raw, p_holm, hl, interval}, per_attribute {key_tonic, mode, tempo, metre: k, n,
  interval}, sources {committed, sealed: status, n, rate, difference, p_raw, p_holm}, misses {key: {class: count}, tempo: {class: count}},
  e57_check {status, ours, recorded}, no_text_attribute, excluded.
- `coverage`: one row per (set, prompt) {id, set, source, status}.
- Files: prompts.json, derangement.json beside result.md. No sealed brief text, no home path.
