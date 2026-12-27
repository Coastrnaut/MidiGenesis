# Data model: MG-4119

## Stream record (`mg.claude_cli.stream_record/1`, additive)

| Field | Type | Meaning |
| --- | --- | --- |
| `safety_stop` | object or absent | present only for a safety stop |
| `safety_stop.category` | string | the system event's `api_refusal_category`, else `unknown` |
| `safety_stop.stop_reason` | string | the result's stop_reason (`refusal`) |
| `safety_stop.terminal_reason` | string | the result's terminal_reason, or empty |
| `safety_stop.safety_stops` | integer or null | as Claude Code reported it |
| `safety_stop.retries` | integer | retry messages seen |
| `refusal_retries` | integer | retry messages seen in any stream (also without a stop) |

## Attempt record (`mg.factory.attempt/1`, additive)

| Field | Value for a safety stop |
| --- | --- |
| `state` | `held` |
| `class` | `safety_stop` |
| `code` | `cli.safety_stop` |
| `safety_stop` | the block above plus `text_kept` (bool) and `incomplete` (true) |
| `next_action` | the plain words of the contract |

States: a safety-stopped cell stays `held`; `factory run` never takes it (it has an attempt); `factory rerun` refuses it.
