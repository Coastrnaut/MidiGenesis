# Data Model: MG-1370

## ProviderResponse (changed, include/midigenesis/ai/ai.h)
| Field | Type | Rule |
|---|---|---|
| refused | bool, default false | true when the reply ended with a refusal stop or failed with kind Refusal; then ok = false |

Not serialised anywhere; the MockProvider default stays false, so scripted text replies are unchanged.

## Failure codes
- `plan.refused`: the plan request ended after one call because the model declined; no repair and no offline plan.
