# Research: MG-3475

## R1 How to recognise "never asks the model by design"
- Decision: a named list in the harness, exempting only an outcome that is offline, has 0 calls and no fallback.
- Rationale: the revision specialist has no provider path (src/orchestration/specialists/revision_specialist.cpp);
  a name list is auditable and recorded in the result. The 0-call/no-fallback condition stops the list hiding a
  failure if the role ever gains a provider path.
- Alternatives: exempt every 0-call offline outcome (would hide a budget-skipped role that never got its call).

## R2 Versioning
- Decision: `model_written_rule` = 2 in new records; absent means the MG-1141 rule (1). Stored records untouched.

## R3 Q11 independence
- Decision: Q11 re-derives the exemption from `roles_offline_by_design` and the outcomes; it shares no code with the
  harness (governance.oracle_independence). The list is read from the record, so Q11 does not hard-code it.
