# Contract: the class `truncated` (adds one row to the MG-3668 class table)

| class | from | cell | run | next_action |
|---|---|---|---|---|
| truncated | a reply, with or without text, whose final stop reason is `max_tokens` or `model_context_window_exceeded` | held (`factory.reply_truncated`) | goes on | the reply was cut off at the output limit; read what came, then `factory rerun --cell N` |

Rules are tried in this order: model refusal, `truncated`, `ok` (text), `malformed` (no text), failures.
The run's arm envelope lists the cell as failed with code `factory.reply_truncated` and reason `held`.
The attempt import refuses it with `factory.record_attempt`.
