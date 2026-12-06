# Contract: E35 analysis result

- `analyze(ctx)` returns {outcome, reason?, primary?, secondary, coverage}; outcome in support, contrary, not_estimable.
- primary: metric, estimate (false-accept rate), interval [lo, hi] (Wilson 95%), upper_bound, false_passes, n_units
  (oracle-invalid inputs), rule_of_three, extra_field_false_passes, crashes, mde "not_applicable: ...". No p.
- secondary: false_reject {rate, interval, n}, per_path, path_disagreements, counterexamples, classes_missing (count per
  path), typed_errors and mg199_baseline (`not_estimable: ...`), seed, per_tool, tools_fuzzed.
- Files under ctx.out_dir: per-class.json, counterexamples.json, coverage.json.
- Studio calls (release, JSON): `toolsafety audit`, `toolsafety fuzz --tools all --per-tool N --seed S`.
