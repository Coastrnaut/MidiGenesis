# Data model: job timing (MG-1326)

## Marks file (input of `job-timing record`)

Line 1 (header): `{"job": string 1..128 [A-Za-z0-9._-], "attempt": integer >= 1, "provider_mock": bool, "provider_called": bool}`.
`provider_called` true with no provider lines gives `unavailable`; false with no provider lines gives `none_sent`; false
with provider lines is `malformed`.
Other lines: `{"mark": "queue_entered"|"started"|"provider_send"|"provider_answer"|"write_started"|"written"|"cancelled", "t_ms": integer}`
or `{"mark": "provider_call", "duration_ms": integer >= 0}`. Exactly one queue_entered, started and one of written (with one
write_started before it) or cancelled; provider_send/answer in pairs, the k-th answer never earlier than the k-th send
(`not_monotonic`, the pair is named), except that a cancelled job may have exactly one send without an answer (`open_call`); provider_call lines and send/answer pairs never mixed in one file.

## Job timing record (`mg.evidence.job_timing/1`, one line of `<run>/job-timing.jsonl`)

| Field | Type | Rule |
|-------|------|------|
| schema | string | `mg.evidence.job_timing/1` |
| job, attempt | string, integer | from the header |
| queue_entered_ms, started_ms, write_started_ms, ended_ms | integer (write_started_ms null when cancelled) | monotonic marks; ended = written or cancelled |
| ended | string | `written` or `cancelled` |
| job_ms | integer | ended_ms - queue_entered_ms |
| queue_ms | integer >= 0 | started_ms - queue_entered_ms |
| provider_source | enum | `measured`, `audit_duration`, `unavailable`, `none_sent`, `open_call` (only when cancelled) |
| provider_first_send_ms, provider_last_answer_ms | integer or null | only `measured`; the first send also for `open_call` |
| provider_span_ms | integer or null | only `measured`: last answer - first send |
| provider_busy_ms | integer or null | `measured` and `audit_duration`: sum of call times; <= span when measured |
| provider_calls | integer >= 0 | 0 for `none_sent`; null for `unavailable`; every send, the open one included, for `open_call` |
| provider_mock | bool | from the header |
| write_ms | integer or null | written - write_started when `written`; null when `cancelled` |
| other_ms | integer >= 0 | job_ms - queue_ms - (span or 0) - (write_ms or 0) |

No other fields. A field shown as null is unknown, never 0.

## Check verdict

Per line: `ok` or one reason, in this order: `malformed`, `provider_copied`, `not_monotonic`, `provider_outside_job`,
`parts_exceed_job`, `source_mismatch`.
