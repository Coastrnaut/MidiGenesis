# Data model: MG-3655

## ApiVerbRoute options
| Field | Meaning |
|---|---|
| model | model id sent and recorded |
| keyLabel | the pinned key's label (never the key) |
| capMicros | the cap (USD micros) the consent names; 0 refuses `route.api.no_cap` |
| maxOutputTokens | answer limit, part of the worst case |
| prices | price table for the worst case and the charge |
| folder | the `claude-api` data folder |
| sheet | prompt sheet id, `create-v1` until MG-3654 |
| chainLayers | the provider chain's layer names (a `key_ring` layer refuses) |

## Route session state
`ready` -> `stopped` (on a spend refusal; reason = failure code and call id). A new session (rebuild) starts `ready`.

## Call record `mg.studio_api_call/1` (calls.jsonl, one open and one close line)
Open: `event:"open"`, `call` (n), `id` (`api-call-<n>`), `route:"api"`, `arm`, `sheet`, `model`, `key_label`, `mock`,
`project` (16-hex hash of the project id), `request_sha256`, `reservation`, `worst_micros`, `at` (UTC ms).
Close: `event:"close"`, `call`, `id`, `outcome` (`ok|failed|cancelled|spend_refused`), `code`, `usage_reported`,
`input_tokens`, `output_tokens`, `cost_micros` (number or null), `request_id`, `at`.

## Consent `mg.studio_api_consent/1` (consent.json per project)
`model`, `cap_micros`, `key_label`, `at`. Covers a send only when all three match the route.

## Open call (scan result)
`id`, `call`, `project`, `model`, `key_label`, `at`.

## Arm label
`<route>/<sheet>/<model>`, for example `api/create-v1/claude-opus-4-1`.
