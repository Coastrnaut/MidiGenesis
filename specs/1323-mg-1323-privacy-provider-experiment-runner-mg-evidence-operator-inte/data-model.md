# Data model: MG-1323

Inputs: MG-1351's wire log lines and `mg.evidence.status_feed/1` (specs/1351-.../data-model.md), read only.

## Row

| Field | Type | Rule |
|---|---|---|
| position | integer | 1-based among sent requests in run order |
| utc | string | the result line's time |
| kind | string | `failure_kind` (snake_case) |
| sent | boolean | not `failed_before_sending` |
| attribution | string | `incident` \| `ambiguous` \| `unrelated` |
| reason | string | incident id; `unconfirmed:<id>`, `no_feed`, `feed_older`; `not_sent`, `kind:<kind>`, `no_incident` |
| counted | boolean | provider-side kind and sent |

Precedence: research R2. Answered requests are not rows; they are counted in the summary.

## Report `mg.evidence.outage_explain/1`

`schema`, `provider`, `mock` (declared label), `feed_saved_utc` (or null), `summary` {`requests`, `answered`,
`failed`, `counted`}, `rows[]`, `incidents[]` {`id`, `confirmed`, `start_utc`, `end_utc`, `covers` (positions)},
`verdict` (MG-1351's `mg.evidence.provider_outage/1` object, unchanged). Compact canonical JSON, LF.

## State

Stateless; nothing written.
