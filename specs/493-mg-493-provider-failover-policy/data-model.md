# Data model: MG-493 Provider failover policy

No schema change. Events (`events` table, MG-319):

| kind | subject | payload (JSON) |
|---|---|---|
| `provider.paused` | provider attempt id (`pat_...`) | `{"reason": "rate_limited"\|"spend_limit"\|"overloaded", "failure_code", "http_status", "retry_after_ms", "choices": [...], "explanation"}` |
| `provider.pause_resolved` | same attempt id | `{"choice": "wait_and_retry"\|"continue_offline"\|"switch_provider"\|"cancel", "actor": "user", "new_attempt"?: "pat_...", "target_profile"?: "...", "consent_confirmed"?: true}` |

A pause is pending when its attempt has a `provider.paused` event and no later `provider.pause_resolved` event.
Payloads hold codes, ids and fixed explanation text only.
