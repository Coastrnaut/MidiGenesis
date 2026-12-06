# Data model: MG-805 (E49)

- **Call**: arm (grammar, bytes, uniform), mode, seed, document (bytes only), cases, valid, invalid, production and
  alternative coverage, findings, status (observed, excluded:timeout, excluded:exit N, refused:exit N).
- **Finding**: arm, mode, seed, document, index, stage, kind, class (crash, timeout, unbounded, rejected_grammar,
  non_idempotent, expectation, stability).
- **Round-trip record**: document, loadable, P1..P5 outcome (held, failed, skipped).
- **Result**: outcome, primary {metric, estimate, failures, n_units, bound, mde}, secondary {arms, classes,
  roundtrip, not_estimable}, coverage. Files: calls.json, counterexamples.json.
