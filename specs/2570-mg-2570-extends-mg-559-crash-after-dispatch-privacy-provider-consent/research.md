# Research: MG-2570

## R1 Which re-requests stay
- Decision: only the repair re-request after a reply that arrived and failed plan validation (MG-061).
- Rationale: a received reply is certain; a failed call may already be processed and charged (owner rule 2026-12-03 in
  resilience.h: only a 429 is resent, inside the budget loop).
- Alternatives: keep resending 429 in requestPlan - rejected (a second, unbudgeted retry layer on top of MG-176).

## R2 Existing expectations
- tests/unit/test_ai.cpp (flaky/broken mock providers) and tests/qt/test_llm_client.cpp (schemaFailureAndHttpErrors)
  use replies that arrive but are invalid; their attempt counts are unchanged. No golden records a provider error in
  the plan path.

## R3 Code and message
- Decision: keep `plan.retries_exhausted` (classed "AI service did not answer" in src/shell/generation_failure.cpp);
  message "provider call failed and was not resent: <describeFailure>".
