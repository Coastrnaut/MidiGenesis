# Data model: MG-3912

Attempt record (`mg.factory.attempt/1`), a cut-off reply:

| Field | Value |
|---|---|
| `class` | `truncated` (new value) |
| `state` | `held` |
| `code` | `factory.reply_truncated` (new value) |
| `stop_reason` | `max_tokens` or `model_context_window_exceeded` |
| `failure` | kind `none`, the code, and a sentence saying the reply was cut off |
| `reply_sha256`, `turns` | as for a finished reply; absent when there was no text |
| `joined` | never present |
| `bench.state` | `stopped` |

State change: sending → held. Only `factory rerun --cell N` leaves it, by a new attempt.
