# C grouping brief (owner decision "C: per capability (Recommended)")

Input: c-input-<G>.tsv: research candidate features (strict-rule behaviours) after removing those inside decided PG groups. Columns: feature_id, label, action, preconditions, artifact, acceptance, n_units, unit_ids, source_keys, merge_note, pg_relation, pg_id.

Group the behaviours into Spec Kit features, one per user-visible capability: the same action family on the same artifact, with shared preconditions. Each behaviour becomes one FR/AC row.

Limits:
- At most 8 AC rows per feature, and about 3 hours of work or less. Split anything bigger.
- Risk classes are kept apart. Privacy, provider, consent and spend asks never share a feature with product or UX asks.
- One actor per feature: musician, operator or researcher.
- Rows with pg_relation=extends become their own feature named "extends PG-NN: ...". Do not merge them into other features. The lead decides whether they fold into the PG feature.
- Do not assign MG ids.

Output c-features-<G>.tsv with one row per AC:
`cap_id(C<G>-001…)  cap_title  actor  risk_class(product|privacy-provider|spend|process)  est_hours  ac_no  behaviour_feature_id  ac_text  pass_fixture  planted_failure  test(name/ctest regex or "to be written")  unit_ids`

Field rules:
- pass_fixture: a concrete input that must pass.
- planted_failure: a concrete wrong implementation that the test must reject.
- Keep both short (25 words or fewer).
- test: name an existing test only if you can see it in the repo (tests/**, read-only); otherwise write "to be written".

Every behaviour feature_id appears exactly once.

Report in 3 lines: the number of behaviours, the number of capability features, the number of splits made for the limits, and the number of named tests.

Rules: no commits. Never open steer.md, docs/lab/owner/**, codex files, reader-receipts/, or any path containing "holdout".
