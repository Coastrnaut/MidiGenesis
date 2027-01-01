# Data model: MG-1379

## Launch prerequisite item (changed)

| field | type | rule |
|---|---|---|
| `name` | string | `brief`, `provider`, `consent`, `budget` (unchanged) |
| `status` | string | `ok`, `refused`, `not_checked` (unchanged) |
| `detail` | string | prose, unchanged, except the brief item of a launch refused before a draft exists and the consent item of an unreadable record (FR-004, Edge Cases) |
| `reason_code` | string | new; present only when `status` is `refused`; equal to the envelope's `error.code`; non-empty |

At most one item is `refused` (consent or budget); the items after it are `not_checked`.

## Refusal error result (changed)

`fallback = {used: false, reason: <prose, unchanged>, reason_code: <error.code>}` in the error result of a consent or
budget refusal only. Other fields (`draft`, `step`, `calls`, `attempt`, `prerequisites`) unchanged.

## Codes (existing, not new)

| cause | code | exit |
|---|---|---|
| no consent for the provider class | `studio.consent.required` | 8 |
| consent store unreadable | the store's code | 8 |
| no budget session | `studio.budget.no_session` | 9 |
| session does not admit the request | `studio.budget.exhausted` | 9 |
| other admission, reservation or dispatch-mark failure | the ledger's code | 9 |
