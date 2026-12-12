# Data model (MG-1280)

- Plan value choice (UI only): field (tempo | meter), brief value text, plan value text, checked (default false).
- On approve: accept list = checked fields in divergence order; decisions = MG-674 `PlanValueDecision` list
  (field, brief, plan, decision plan_accepted | brief_kept, source accept_plan_value | default | invalid_plan_value).
- Stored: adoption event `orch.llmplan.adopted` payload `decisions` (existing key). Nothing else persisted.
