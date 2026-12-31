# Data Model: MG-4745

One new stored field; the others exist.

| Field of record.json | Rule |
|---|---|
| `code` | `cli.session_limit`, `cli.weekly_limit`, `cli.model_limit`, `cli.credit_limit` or `cli.usage_limit` in all cases of the table in spec.md |
| `limit` | as in MG-4047: `kind`, `source`, `words`, `model`, `reset_text`, `resets_at`; only with one of the codes above |
| `limit_text` | `{incomplete: true, files: [...]}`, every file with text, each once |
| `kept_files` | `["reply-1.txt", ...]`; only when the song ended otherwise than by the limit that was in the output |
| `limit_answers` | new: the number of answers of the model before the limit, 0 or more; only beside `limit` |
| `next_action` | text of the advice; holds no rerun command |

A record without `limit_answers` (older): the stored output is counted when shown; if it can't be read, the number is not known and nothing is said about it.

Shown only, never stored, for an old record: `note`, and `limit_recorded_as` with the recorded code, in the JSON of `factory status`.
