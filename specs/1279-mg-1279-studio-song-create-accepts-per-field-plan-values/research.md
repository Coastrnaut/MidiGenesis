# Research (MG-1279)

## Decision 1: reuse the MG-674 decision functions

- Decision: `planValueDecisions`, `applyPlanValueDecisions`, `planValueDecisionsJson` and the `adoptAndStart` overload
  with `acceptPlanValue` (src/orchestration/llm_song_plan.cpp).
- Rationale: one decision record for CLI, studio and tests; MG-674 already tests the core rule.
- Alternatives: re-implementing in the CLI (rejected: two rules).

## Decision 2: apply at review, record at review and at adoption

- Decision: the review step computes the decisions after restoring the brief (so unnamed fields keep the brief) and
  stores them in the flow record; generate adopts with the same accept list so the adoption event carries them.
- Rationale: `--until review` already reports the reviewed plan; the generation plan hash must reflect the decision.

## Decision 3: refusal codes

- Unknown field: `studio.usage.accept_plan_value` (exit 2 via the `studio.usage.*` rule), message names the field and
  the accepted ones; checked before the draft branch is created.
- Late flag (flow past generate, plan adopted): same code, exit 2, nothing changed.

## Decision 4: option mapping

- `Parsed.all["accept-plan-value"]` keeps every value in order (chore C28 mechanism); mapped to a JSON array so the
  schema (`array of string`) validates it.
