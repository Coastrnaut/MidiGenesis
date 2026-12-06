# Data model: MG-685

## Provider selection (per command, never stored)
| Field | Type | Notes |
|---|---|---|
| provider_class | `offline` \| `mock` \| `replay` | `local`/`cloud` listed, refused with 7 |
| provider | string | provider name (`replay:<recorded provider>` for replay) |
| is_mock | bool | true for mock and replay, false for offline |
| live | bool | always false |
| cost_usd | number | 0 |
| file_sha256 | string \| null | sha256 of the mock script or audit file |
| consent_scope | `mock` \| `replay` \| null | null for offline |

## Mock script `mg.mock_script` v1
`{"format":"mg.mock_script","version":1,"name"?:string(1..64),"replies":<mg.authored_replies v1>,"faults"?:<mg.fault_schedule v1>}`.
Unknown top-level keys are refused (`studio.parse.provider_file`).

## Consent record (workspace preference row, scope `studio.consent`, key = consent scope)
`{"format":"mg.studio.consent","version":1,"scope":"mock|replay","flag":"--i-agree","actor":"cli","recorded_at":"<UTC>"}`.
Created only by `consent record --i-agree`; re-recording replaces the time.

## Budget session (MG-485 tables)
Label (1..64), limits (requests, input tokens, output tokens, cost micro-USD; 0 = unlimited), attempts with states
reserved -> dispatched -> completed | failed_unsent | failed_sent | cancelled (open attempts after a crash: uncertain).

## Provider run manifest `mg.studio.provider_run` v1 (content-free)
format, version, outcome (`sent` | `offline` | `would_send` | `consent_required` | `budget_refused` | `provider_failure`),
error_code (string|null), exit (int), provider_class, provider, is_mock, live, cost_usd, file_sha256, consent_scope,
budget_session, attempt {id, state} | null, delivery (`delivered` | `failed` | `uncertain` | `not_sent`),
provider_calls (0 or 1), resent false, switched false, fallback false, request_hash, response_hash (string|null),
redaction_altered (replay only, else false).
