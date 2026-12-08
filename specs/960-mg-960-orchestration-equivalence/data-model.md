# Data model: MG-960

- **Section**: status (in-progress | complete), inputs rule, registration statement, rows[9], identity table,
  volatile list, key tables, raise maps, path-map proposals, open items, research checks.
- **Row** (O1..O9): features[], inputs[] (path or description, class D|S|P|I-intermediate), compared[] (file names),
  per-field verdicts (identical | within_tolerance | different), old_rev, new_rev, planted[] , verdict
  (pass | pending | different | deviation), deviation_ref (required when verdict is deviation).
- **Planted case**: name, old verdict and record, new verdict and record, match (yes | no).
- **Identity field (5.3)**: file, field path, declaring feature, declaring commit, group merge commit, hash effect.
- **Key class row (condition 10)**: command, key, source file, class (required | optional), emitter citation (file:line),
  old default (optional only).
- **Raise map row (condition 5)**: old raise site (file:line), new record kind (technical_failure | refusal | usage), exit
  code, error code.
- **Path-map proposal**: old path, new command, commit, CTest names.

Validation: a `pass` row has planted count >= its minimum and every match yes; `complete` status has no `pending` row.
