# Contract: plan refusal (MG-1370)

1. `complete()` adapters (ModelPlanProvider, ProviderChain, OpenAiCompatibleProvider): if
   `r.stopReason == StopReason::Refusal || r.failure.kind == FailureKind::Refusal` then `refused = true`, `ok = false`,
   `text` cleared, `error` = describeFailure or "the model declined the request".
2. `requestPlan`: `if (resp.refused)` push "refused by the model (not repaired)" to the report and return
   `plan.refused` before the `!resp.ok` branch.
3. `planWithFallback`: `if (!p && p.error().code == "plan.refused")` set the note and return `p` (no algorithmic plan).
4. `planWithStructuredFallback`: `if (sr.failure.kind == FailureKind::Refusal)` return `Result::fail("plan.refused", ...)`
   with the note; nothing more is sent.
5. Unchanged: non-refusal invalid replies are repaired (bounded); other failures fall back offline with the note.
