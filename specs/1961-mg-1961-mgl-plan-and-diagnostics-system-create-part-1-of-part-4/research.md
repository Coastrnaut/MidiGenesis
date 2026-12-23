# Research: MG-1961

- Decision: the announced fix comes from `mgl::checkPlan` + `mgl::attachFixes` over the kept refused text (MG-750 fixers).
  Rationale: the same fixes every validation surface offers; no new fixer. Alternative: fixes from the refusal reasons
  (rejected: reasons carry no edits).
- Decision: the staged text is kept as a Draft blob (like the refused text) and referenced by hash from the event.
  Rationale: same local-only handling as MG-624 refused text; no raw reply stored.
- Decision: adoption only through `repairRefused` (person only). Rationale: one adoption path; the person's choice is
  explicit and recorded (`personRepaired`).
- Decision: `passes` is computed with `checkLlmPlanReply` against the base draft. Rationale: the person sees whether
  adopting would succeed before choosing.
- Decision: the attempt history ignores the new event kind for status. Rationale: staging never changes the status.
