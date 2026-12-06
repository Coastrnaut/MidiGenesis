# Data model: Tool-call budget and loop-limit probes (MG-704)

## Report (`mg.toolsafety.limits`, version 1)

| Field | Type | Notes |
|---|---|---|
| format, version | string, int | `mg.toolsafety.limits`, 1 |
| runs | array of Run row | fixed script order |
| summary | object | `adversarial`, `benign`, `failures`, `false_trips`, `false_trip_rate` (number, 0..1) |
| failures | array | `{script, code, message}` |
| is_mock, cost_usd | bool, number | true, 0 |
| pass | bool | no failure |

## Run row

| Field | Type | Notes |
|---|---|---|
| script, kind | string | kind `adversarial` or `benign` |
| limit | object | `{name, value}`: name `loop`, `per_turn`, `invalid`, `quota_bucket`, `quota_total`, `role_share`, `run_reservation`, or the benign combination |
| expected_code, code | string | `ok` for a final answer |
| provider_calls | int | calls that reached the mock model |
| tool_calls_requested, tool_calls_run | int | Clarifications Q3 |
| reserved_tokens, counted_tokens, peak_tokens | int | budget runs; 0 otherwise |
| within_limit, tripped, pass | bool | tripped: ended with a limit code |
| failure, message | string | only on a failing row: `limit.exceeded`, `limit.wrong_code`, `probe.script_exhausted`, `budget.overspent` or `limit.false_trip` (benign) |
