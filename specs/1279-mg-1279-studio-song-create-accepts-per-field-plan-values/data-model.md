# Data model (MG-1279)

- Params: `accept_plan_value`: array of 1..2 strings (each 1..32 chars) from repeated `--accept-plan-value`.
- Plan value decision (MG-674 `PlanValueDecision`): `field` (tempo | meter), `brief`, `plan`, `decision`
  (plan_accepted | brief_kept), `source` (accept_plan_value | default | invalid_plan_value).
- Flow record (`studio.song` draft, schema mg.studio.song/1, additive keys): `accept_plan_value` (array as given, set at
  review), `plan_value_decisions` (array of decisions).
- Adoption event (`orch.llmplan.adopted` payload, existing key from MG-674): `decisions`.
- Result: `plan.decisions` (from review on); `song status`: `plan.decisions` when recorded.
