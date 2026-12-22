# Contract: stated marks of a plan draft (MG-2222)

`orch::PlanStatedValues orch::planStatedValues(const orch::PlanDraft& draft)` (mg_core, Qt-free, pure).

- `tempo == true` exactly when `planBriefText(draft)` holds a `Tempo:` line while `defaults.planDecides` is set.
- `metre == true` exactly when it holds a `Metre:` line while `defaults.planDecides` is set.
- `key == true` when the draft carries a key or the prose states one; no `Key:` line is added for a prose key.
- The function never changes any request bytes; plan prompt versions 1 to 7 are untouched.

Test: `backlog.cap_0581.ac01` (program `plan_stated_values_check`, prints `plan_stated_values_check: OK`).
