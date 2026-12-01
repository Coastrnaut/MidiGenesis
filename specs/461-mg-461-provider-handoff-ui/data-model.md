# Data model: MG-461 Provider handoff UI

No new records: each switch is an MG-360 `task.assignment` event (version + 1, actor user, reason "resume: provider
switch; consent confirmed" or "resume: continue offline") written by the MG-494 router.

Computed view:

| Entity | Fields |
|---|---|
| HandoffScope | session, role ("" = all), keys (empty = all) |
| HandoffTarget | profile ("offline" or "pp_" + 16 hex), label, model |
| HandoffTaskPlan | task, key, role, state, currentProfile, action (switch, keep_done, keep_in_progress, keep_unresolved, keep_offline_role, keep_same_profile), reason, context {bytes, estimatedTokens, hash, baseRevision, tools, error} |
| HandoffBudget | required, label, exists, limits, usage, remainingRequests (absent = no limit), sufficient, text |
| HandoffPreview | target, tasks, switching, consentRequired, budget, contextPreview, text |
