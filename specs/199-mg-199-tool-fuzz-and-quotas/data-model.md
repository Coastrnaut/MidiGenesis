# Data model: MG-199

## QuotaPolicy (defaults)

| Field | Default | Meaning |
|---|---|---|
| maxArgumentBytes | 524288 | compact JSON size of `arguments` of one call |
| serverPerMinute / serverBurst | 600 / 120 | server-wide token bucket (all tool calls) |
| sessionPerMinute / sessionBurst | 240 / 60 | per-session token bucket (calls naming an open session) |
| sessionTotal | 5000 | calls per session lifetime |
| enabled | true | false disables buckets and totals (argument bound stays) |

## QuotaTracker state

- server: tokens (microtokens, integer), last refill time.
- per session id: tokens, last refill time, calls used. Entries for sessions that no longer exist are pruned on each check.

## QuotaDecision

`allowed` | refusal {code, message, retryAfterMs}. Allowed calls consume one server token and, with a session, one session token
and one session call.

## workspace.quota output

`{policy:{max_argument_bytes, server_per_minute, server_burst, session_per_minute, session_burst, session_total, enabled},
session:{calls_used, calls_remaining, tokens_available}}` (session part when `session_id` given and open).
