# Contract: E60 analysis result

- `analyze(ctx)` returns {outcome, reason?, primary?, secondary, coverage}; outcome in support, contrary, not_estimable.
- primary: metric, estimate (stale_disjoint refusal rate), refused, n_units, mde "not_applicable: ...".
- secondary: stale_conflict_refusal, control_commit, refusal_codes {class: {code: n}}, per_workspace, cases, property.
- `ctx.workspace_import(config, source, into, seed)` -> (exit code, envelope); attempt kind `setup`.
- Studio calls (release, JSON): `info --project`, `snapshot --project --out --overwrite`,
  `edit apply --project --ops --base-revision`. No p, no interval.
