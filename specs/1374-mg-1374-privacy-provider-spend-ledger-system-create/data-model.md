# Data model: MG-1374

## ProviderBudget (role.h) - new field

| Field | Type | Rule |
|-------|------|------|
| outputLimitConfigured | bool, default false | true only when `roleProviderBudget` copied a person-configured limit (256..32768) |

## OutputLimitSent (role.h) - new

| Field | Type | Rule |
|-------|------|------|
| tokens | int > 0 | the `max_tokens` the request carried |
| source | enum | `configured`, `step_default`, `provider_max`, `budget_left` (the last rule that lowered it) |

`Provenance::outputLimits`: one entry per sent request (single request and every tool-loop turn), in send order. JSON
`output_limits: [{"tokens": n, "source": "..."}]` only when non-empty; absent in older records (read as not recorded).

## Conservative input bound (budget.h) - new

`std::optional<std::int64_t> conservativeInputBound(const StructuredRequest&)`; nullopt = unmeasurable. Always
`>= estimateInputTokensUpperBound(req)`. Constants `kToolPreambleAllowanceTokens = 600`,
`kInputBoundUnknownCode = "budget.input_bound_unknown"`.

## ReservationRequest (provider_budget.h) - new optional fields

| Field | Type | Rule |
|-------|------|------|
| boundInputTokens | optional int64 | conservative bound; used only under an input or cost limit |
| boundCostMicros | optional int64 | cost of the bound at the person's prices, rounded up; nullopt = unknown |
| boundUnknown | bool | the request has an unmeasurable block; refused under an input or cost limit |

Unset fields = old route. The stored attempt keeps `reservedInputTokens` (the bound when it was used).

## Synthetic fixture (tests/fixtures/spend_limits/synthetic-requests.json)

`{"schema": "mg.spend_limits.synthetic/1", "requests": [{"id", "label": "synthetic", "system", "turns", "tools",
"reference_tokens"}]}`; at least one mostly non-Latin request, one with a tool declaration over 8 KB and one with an
image block (expected unmeasurable).
