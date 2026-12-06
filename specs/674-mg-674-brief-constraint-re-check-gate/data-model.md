# Data model (MG-674)

- BriefFieldStatus: field (tempo | metre | key | length | sections), status (kept | broken | unsatisfied_before | not_stated | fixed), requested, before, after (instrument texts).
- RecheckResult: fields (fixed order), broken (subset, same order); refused = broken non-empty.
- PlanValueDecision: field (tempo | meter), brief, plan (texts), decision (brief_kept | plan_accepted), source (default | accept_plan_value | invalid_plan_value).
- Adoption event `plan.llm.adopted`: existing fields + `decisions` (list of PlanValueDecision) when divergences exist.
