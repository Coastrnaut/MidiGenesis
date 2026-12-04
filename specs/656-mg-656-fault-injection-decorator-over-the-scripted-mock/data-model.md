# Data model: Fault-injection decorator (MG-656)

## FaultClass
`none`, `refusal`, `malformed_output`, `truncated_stream`, `timeout`, `rate_limited`, `server_error`, `uncertain_delivery`, `latency`, `usage` (`none` is never written in a schedule; it is the record value of an unscheduled call).

## FaultEntry
| Field | Type | Rule |
|---|---|---|
| call | int | >= 1, unique within a schedule |
| fault | FaultClass | one of the nine schedulable classes |
| http_status | int | `rate_limited`: 429 only (default 429); `server_error`: 500-599 (default 500); not allowed elsewhere |
| retry_after_ms | int | `rate_limited` only, >= 0 |
| latency_ms | int64 | any class, >= 0, default 0 |
| input_tokens, output_tokens | int64 | `usage` only, both required, >= 0 |
| text | string | `malformed_output` only |
| cost_usd | number | optional; must be 0 |

## FaultSchedule
`id` (string, may be empty), ordered `entries` (sorted by call at load).

## FaultRecord (one per counted call)
call, fault, failure_kind (snake_case or `none`), failure_code, http_status, latency_ms, usage {input_tokens, output_tokens, reported}, cost_usd = 0, delivery (`delivered` | `failed` | `uncertain`), label = `mock`.

## State
Counted calls advance 1, 2, ...; each consumes one authored reply; schedule entries with call > last counted call are `not_reached`.
