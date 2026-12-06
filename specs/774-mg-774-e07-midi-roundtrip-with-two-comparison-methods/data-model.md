# Data model: MG-774 (E07)

- Unit: `{unit, kind: engine_fixture|r6_song|recorded_plan, seed, label}` (label `recorded <model> <date>` for plans).
- Comparison: `{notes_a, notes_b, exact, lost, added, diffs: [{kind: notes|tempo|metre, track, count}], f1: {tp, fp, fn,
  precision, recall, f1, unmatched}, tempo_identical, metre_identical, unreported: [...], reported: [...]}`.
- Drop item (from export_report.json): `{kind, target, track, disposition, detail}`.
- Result: outcome, primary {metric, estimate, notes, exact, n_units, mde}, secondary {tempo_metre, drop_report,
  paths, rt_c08_2, rt_c19_2}, coverage.
