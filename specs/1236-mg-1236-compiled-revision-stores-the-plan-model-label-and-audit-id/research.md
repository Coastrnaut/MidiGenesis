# Research: plan origin on compiled versions

## R1 Where to store
- Decision: a `plan_origin` object in the version's `revision.committed` record, like the MG-378 provider label.
- Rationale: same transaction as the version, verified on read (unknown keys are already reported as damage), no
  migration. Alternatives: a new revisions column (migration, schema pin change); the audit row's one-time link
  (MG-490) alone (does not put the label on the version; the history would need a join).

## R2 Who supplies the audit id
- Decision: the caller names it (`--plan-audit-id`); never inferred from the latest exchange.
- Rationale: inference is exactly the planted "label copied from the last provider" failure.

## R3 Which rows qualify
- Decision: completed outcome and a non-empty model; label stored verbatim (mock labels stay mock).
