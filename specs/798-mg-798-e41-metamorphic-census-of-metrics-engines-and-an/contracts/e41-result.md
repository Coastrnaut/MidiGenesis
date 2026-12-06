# Contract: E41 analysis result

`analyze(ctx) -> dict` (runner contract specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md):
- outcome: support | contrary | not_estimable (reason, coverage)
- primary: metric, estimate (share of declared pairs that hold), held, declared, violated, unchecked,
  detectable_rate_max, detectable_rate_nominal, mde "not_applicable: check ..."
- secondary: by_relation, by_family, inapplicable, violations [{metric, relation, case_seed, notes, original_notes,
  file}], identity_cases, canary {flagged, pairs}, components {suite: {holds, fails, not_declared, sha256, fails_list}},
  declarations_sha256, registry_size, outside_primary {known-change, undeclared}
Files in ctx.out_dir: pairs.json, counterexamples/ (written by the product).
