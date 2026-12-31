# Data Model: MG-4610

`<data folder>/projects/<song id or studio-song>/provider/claude-cli/intents.jsonl`, one JSON object per line, only ever appended.

| Field | Meaning | Rule |
|---|---|---|
| `schema` | `mg.studio_cli_intent/1` | required |
| `event` | `intent` or `seen` | required |
| `id` | own id of the call, 32 hex characters from a random source | required; unique among `intent` lines |
| `call` | call number of the route | required for `intent` |
| `request_sha256` | the preview's `outboundSha256` | required for `intent` |
| `song` | song id or `studio-song` | required for `intent` |
| `unsaved_song` | the song was in memory only; the line is in `studio-song` | only when true |
| `verb`, `model` | as in the call record | required for `intent` |
| `at` | seconds since 1970, UTC | required |

No other field is written.

`calls.jsonl` records gain:

| Field | Meaning |
|---|---|
| `intent` | the id. A record without it is from before this feature and closes nothing |
| `reply_saved` | only `false`: answer text came and its file couldn't be saved. `reply_kept` keeps its meaning |

States of an intent without a `seen` line:

| Record with its id | Lock | State |
|---|---|---|
| no | taken | running |
| no | free, or can't be created | open, "possibly charged" |
| yes, `reply_saved: false` | any | text not saved |
| yes | any | closed |

With a `seen` line: not in the notice, still in the list of earlier sends. A reader gets these calls with `CliSeenCalls::Included`, each with its state and the mark
`seen`; unreadable lines before a `seen` line are then counted, too.

Lines that can't be read are said until the next `seen` line after them. When nothing else is named, "Mark as seen" writes a `seen` line with the id
`unreadable`. Lines of `calls.jsonl` that can't be read are said only while a call has no record.
