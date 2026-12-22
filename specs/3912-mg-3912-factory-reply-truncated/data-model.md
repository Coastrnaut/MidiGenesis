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

Attempt record of a continued answer (every other record has no `continuation` field):

| Field | Value |
|---|---|
| `class`, `state`, `code` | `continued`, `held`, `factory.cli_continued`; with the setting `ok` or `truncated` as the rules say |
| `continuation.allowed` | the arm's setting |
| `continuation.signs` | any of `synthetic_message`, `num_turns`, `output_tokens`, `message_ids`, `reply_stop_reason` |
| `continuation.ended_by_factory` | true when the factory ended its process |
| `continuation.num_turns`, `continuation.output_tokens` | from the result line; null when it never came |
| `continuation.max_tokens` | the arm's limit |
| `continuation.replies[]` | `stop_reason` and `output_tokens` (null when not given), `text` (held text), `cut_off` (a synthetic message followed) |
| `continuation.replies[].text_sha256` | the sha256 of `reply-N.txt`, the text of reply N; null without text |
| `continuation.rule` | `not_allowed`, `one_text`, `last_alone`, `joined`, `undecided`, `last_reply_cut_off` or `failed` |
| `continuation.set_aside` | the numbers of the replies whose text is not used; only with `last_alone` |
| `continuation.kept` | the number of the reply whose text is in `reply.txt`, 1 for the first; null without text |

Arm (`mg.factory.arm/1`): `allow_continuation`, only `true`, only route `cli`.

State change: sending → held. Only `factory rerun --cell N` leaves it, by a new attempt.
