# Data model: MG-798

- Pair: metric, family (id prefix before the first dot), relation, kind (invariant | equivariant | known-change |
  undeclared), cases, applied, passed, violations, unknown, not_checkable, inapplicable {reason: count}, identity,
  state (held | violated | unchecked | outside), counterexample {case_seed, notes, original_notes, file}.
- Component verdict: suite (engines | analyzers | export), component, relation, verdict (holds | fails |
  not_declared | not_checkable), cases, applied.
