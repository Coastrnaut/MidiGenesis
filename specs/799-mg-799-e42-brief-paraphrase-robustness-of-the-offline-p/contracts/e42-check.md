# Contract: E42 analysis result

- `analyze(ctx)` returns {outcome, reason?, primary?, secondary, coverage}; outcome in support, null, contrary,
  not_estimable.
- primary: metric, estimate, interval [lo, hi], lower_bound, threshold 0.9, fields {five explicit fields: rate},
  n_units (pairs), n_clusters (briefs), mde "not_applicable: ...". No p.
- secondary: agreement (per field incl. genre, per class), silent_defaults, parse_failures, excluded, mock {rows,
  labelled}, paraphrase_set_sha256.
- Files under ctx.out_dir: pairs.json, agreement.json.
- Studio calls (release, JSON): `song create --brief --until generate --seed --input --plan-out --overwrite`
  (+ `--project --provider mock:` for the mock check), `consent record`, `budget set`; setup `import` (mock project).
