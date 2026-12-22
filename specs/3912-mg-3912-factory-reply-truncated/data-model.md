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
| `continued` | true, a plain mark; also in `bench.continued` |
| `continuation.pieces` | how many replies hold text |
| `joined.seams[].line` | the line of the seam in `joined.txt`, from 1 |
| `joined.seams[].removed` | the lines of the first copy that a repeat took out (FR-028); absent in older records |
| `joined.bar_rule` | true when the join passed the BAR check (FR-022); absent in older records and in other joins |
| `continuation.rule` | `not_allowed`, `one_text`, `last_alone`, `joined`, `undecided`, `last_reply_cut_off`, `limit_reached` or `failed` |
| `continuation.set_aside` | the numbers of the replies whose text is not used; only with `last_alone` |
| `continuation.kept` | the number of the reply whose text is in `reply.txt`, 1 for the first; null without text |

Record of a cell whose text could not be stored: `state` `held`, `code` `factory.reply_unsaved`, `bench.state` `stopped`.

Record of an answer that ended with the limit error: `class` `limit_reached`, `state` `failed`, `code`
`factory.reply_limit_reached`, `bench.state` `stopped`, `continuation.rule` `limit_reached` when it was continued, and
`limit_reached` with `replies`, `output_tokens` (null when not given), `text` (did any text come) and `message` (Claude Code's own
words, never a reply). Other records have no such field.

Song record of a joined or continued cell (other songs have none of these fields):

| Field | Value |
|---|---|
| `reply.txt`, `reply-last.txt` | the text that the runner chose; the raw last reply when it is another text |
| header `from_cell.text` | `file` (`joined.txt` or `reply.txt`), `sha256`, `last_reply_sha256`, `rule` |
| header `from_cell.text.warnings` | one text per seam inside a line or at a line end, with its line number; absent without such a seam |
| header `from_cell.joined_reply` | true |
| result event `reply_sha256` | the sha256 of the text that the runner chose |
| result event `joined_reply`, `last_reply_sha256` | true; the sha256 of the raw last reply |

| header `from_cell.text.pieces`, `.num_turns`, `.accepted_by` | texts, turns, and the person who accepted the join, when one did |

`acceptance.json` beside the attempt (`mg.factory.join_acceptance/1`): `cell`, `author`, `accepted_at`, `joined_sha256`, `seams[]`.
Run envelope: the outcome of a delivered continued cell has the reason `continued`. Index note: "from several replies".

Arm (`mg.factory.arm/1`): `allow_continuation`, only `true`, only route `cli`.

State change: sending → held. Only `factory rerun --cell N` leaves it, by a new attempt.
