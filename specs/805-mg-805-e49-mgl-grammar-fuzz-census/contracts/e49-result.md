# Contract: E49 analysis result

`analyze(ctx) -> dict` (runner contract specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md):
- outcome: support | contrary | not_estimable (with reason and coverage)
- primary: {metric, estimate (bounded-failure rate of arms 1-3), failures, n_units, rule_of_three_upper or null,
  mde: "not_applicable: census ..."}
- secondary: {predicate: {crashes, timeouts, rejected_grammar_sentences, non_idempotent_formats}, arms: {arm: {...}},
  roundtrip: {P1..P5 rates, not_loadable}, expectation_misses, distinct_findings, unmeasured: {name: reason}}
- coverage: [{arm, seed, status}]
Files in ctx.out_dir: calls.json, counterexamples.json.
