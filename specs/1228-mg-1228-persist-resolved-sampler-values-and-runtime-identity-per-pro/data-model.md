# Data Model: MG-1228

## CallIdentityRecord (`mg.provider_call_identity/1`, one JSON line)
| field | type | notes |
|---|---|---|
| schema | string | `mg.provider_call_identity/1` |
| call | int >= 1 | order within the log's writer |
| provider | string | provider name (no host, no key) |
| provider_kind | string | `claude` / `local_compatible` / `mock` / ... |
| model | string | requested model id |
| sampler | object | `temperature`, `top_p`, `top_k`, `seed`, `max_tokens` -> SamplerField |
| runtime | object | `weights_sha256`, `runtime_name`, `runtime_version` -> RuntimeField |

SamplerField: `{"state":"requested","value":<number>}` | `{"state":"provider_default"}`.
RuntimeField: `{"state":"known","value":<string>}` (weights also `"source":"file"|"server"`) |
`{"state":"unavailable","reason":<non-empty string>}`.

Validation on read: every field present; states from the lists above; `value` present iff requested/known; reason
non-empty iff unavailable; weights value 64 lowercase hex.
