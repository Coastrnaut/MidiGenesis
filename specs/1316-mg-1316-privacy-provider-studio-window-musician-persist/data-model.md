# Data model: MG-1316

## `plan.llm.request` event (existing, schema unchanged)

New optional fields on the first request of a retry attempt only:

| field | value | rule |
|---|---|---|
| `retryOf` | the failed attempt id | present only on a retry attempt's turn 1 |
| `kind` | `"retry"` | as `"continuation"` today (MG-1128); absent on first and repair requests |

Every other field (`attempt`, `turn`, `requestDigest`, `briefHash`, `provider`, `providerKind`, `model`, `mock`) as
`recordRequest` writes them (llm_song_plan.cpp:787-801). Older readers ignore the new fields.

## PlanAttemptView (existing)

- New `std::string retryOf` (empty when absent).
- Used: `status`, `failureKind`, `provenance.requestDigests[0]`, `provenance.briefHash`, `provenance.provider`,
  `provenance.model`.

## Retry rule (states)

```text
newest attempt ProviderFailed/rate_limited, nothing in flight --press--> new attempt recorded (retryOf) --send x1-->
  Proposed | Refused | ProviderFailed(...) (rate_limited again: Retry offered again)
```

Refusals (nothing recorded, nothing sent): `orch.llmplan.not_rate_limited`, `orch.llmplan.retry_provider`,
`orch.llmplan.retry_changed`, `ws.service.read_only`.
