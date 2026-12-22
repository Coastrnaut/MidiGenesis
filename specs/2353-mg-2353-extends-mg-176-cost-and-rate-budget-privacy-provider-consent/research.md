# Research: MG-2353 part 1

## R1 Which caps trigger the refusal
- Decision: cost, output-token and total-token caps (the dimensions whose worst case includes the output).
- Alternatives: every limit - rejected (request count, input, duration and pace do not depend on the output limit).

## R2 Existing callers
- StructuredRequest.maxTokens defaults to 1024; adapters and ModelPlanProvider pass positive values, so no existing test
  or golden sends a non-positive limit under a cap. Tests with maxTokens 0 run without such caps.

## R3 Failure kind and order
- Decision: invalid request, code `budget.max_tokens_missing`; after the RP-179 `budget.price_missing` check, before
  the cap crossings (no approver call, no cap hit).
