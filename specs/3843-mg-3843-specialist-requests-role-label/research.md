# Research: MG-3843

## R1: Where the empty label comes from
- Decision: `runSpecialist` never sets `SpecialistOutput::provenance.role`; `providerCommentary` passes that provenance
  to `askProvider`, which copies `prov.role` into `req.role` only when the request has none. The review specialists
  (`analyseBass`, `analyseForm`, ...) set their provenance role first, so only the generation path is affected.
- Rationale: one root cause covers all five roles (form, melody, bass, rhythm, orchestrator) and every tool-loop turn.
- Alternatives considered: setting `req.role` inside `providerCommentary` from `guideRole` (also covers the stage but
  leaves the provenance unlabelled, so the role outcome would still depend on the coordinator's fallback); rejected.

## R2: Byte-identity
- Decision: no saved output changes. `Coordinator::account` already fills an empty outcome role from the step role, the
  label is never serialised to a provider nor hashed (MG-833 FR-009), and offline runs send nothing.
- Rationale: verified by reading `coordinator.cpp` (account) and `ai/provider.h` (role field comment).

## R3: How to prove "found by label"
- Decision: a mock that cuts the first request whose label is `bass_specialist` (no prompt fallback) and the MG-2826
  summary line "bass: truncated, fallback used"; the provider-ledger case wraps the mock in
  `ws::PersistentBudgetProvider` and reads the attempts' roles.
- Alternatives considered: matching the system prompt (the MG-2826 workaround); rejected because it does not test the label.
