# Data model: MG-3622

- **Weight units**: profile -> {metric: units}; funk derives from rnb (20 units); industrial overrides (11 units, zero
  weights dropped); unknown profiles refused.
- **Side**: score, coverage, known_units, total_units, unknown[], terms[{metric, value, units, share, contribution}],
  product_score, absolute_error, above_goal.
- **Relation**: status (shared terms match | differ), midi_only, formula, predicted_midi, error, independent_votes=false, note.
- **Difference**: side, metric?, field (weight | contribution | score | value), product, independent.
- **Audit record**: contracts/audit-record.md.
