# Data model: MG-808 (E51)

- **Passage**: id, kind (rule, worked_example), rule groups, notes file, SMF file, labels (expected findings with
  match keys, expected_absent rules, hard_negative).
- **Tally** per (checker, rule): tp, fp, fn, hard-negative false alarms; precision/recall with Wilson (lo, hi); F1.
- **Verdict** per rule: holds | fails | undetermined.
- **Disagreement**: passage or song, seed, rule, match key, product flag, reference flag, detector flag, category
  (definition_difference: product and reference agree, detector differs; product_error: product differs from detector
  and reference agrees with detector; reference_error: the reverse).
- **Result** (result.json via the runner): outcome, primary {metric, per_rule, controls, mde: "not_applicable: check"},
  secondary {kappa, reference, disagreement counts}, coverage.
