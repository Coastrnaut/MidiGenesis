# Data Model: MG-3020

## Window outcome (additive fields of window_outcomes entries)
| Field | Values |
|---|---|
| attempt_state | accepted \| attempted \| never_attempted |
| not_sent_reason | time_stop \| budget \| cancel \| halt \| before_sending (never_attempted only) |
| source_response | {"source": "provider", "recorded": true, "request_id", "text_sha256", "stop_reason", "failure_code"} \| {"source": "provider", "recorded": false} \| {"source": "offline_engine"}; absent for never_attempted |

## Summary row (additive)
`attempt_states`: {accepted, attempted, never_attempted} with sum = window count, or the string "not_recorded".
