# Data model (MG-711)

- GenSize {maxTracks 1..8, maxBars 1..64, maxNotesPerBar 0..32, drums bool, sections bool}.
- RelationCase {relation key, mr::RelationParams, velocity factor, description}.
- CaseVerdict: pass | violation | inapplicable | unknown | not_checkable.
- RunReport {metric, relation, kind, map, tolerance, seed, cases, applied, identity, inapplicable{reason: n}, unknown,
  not_checkable, passed, violations, first_violation, bound (3/applied or null), counterexample?}.
- Counterexample {score, case index, case seed, relation case, before, after, notes, steps tried, steps accepted,
  end reason fixpoint|step_limit}.
