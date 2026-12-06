# Contract: E63 result (result.json via the runner)

- `outcome`: support | null | contrary | not_estimable (FR-005); `reason` when not support.
- `primary`: metric, estimate (held-out minus tuning), interval (two-sided 95%), lower_one_sided_95, margin -0.15,
  p_raw (one-sided bootstrap, difference at or below the margin), method (percentile_bootstrap_ci), n_units
  (held-out), n_tuning, mde, mde_unit, rates, grammar.
- `secondaries`: three rows {id (E63.derangement, E63.source_committed, E63.source_sealed), n_units, method,
  alternative, p_raw (null when not computable), estimate, interval, step_down_rejected}; no adjusted value (MG-709).
- `secondary`: per_attribute {key_tonic, mode, tempo, metre: k, n,
  interval}, sources {committed, sealed: status, n, rate, difference}, misses {key: {class: count}, tempo: {class: count}},
  e57_check {status, ours, recorded}, grammar, no_text_attribute, excluded, refused, deviations.
- `coverage`: one row per (set, prompt) {id, set, source, status}.
- Files: prompts.json, derangement.json beside result.md. Sealed briefs by id only in these files (attempts.jsonl records call arguments, FR-008); no home path.
