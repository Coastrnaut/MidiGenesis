# Data model: Earlier sends from every place

**EarlierSend**: `at` (UTC to the second, as text), `to` (AI and model), `cutOff` (no end is recorded: it may have been sent).

**EarlierSends**: `sends` (oldest first), `damagedLines` (count over all records), `unread` (names of the places that can't be read, in the order of the contract), `noFolder` (the song has no folder).

**Line `song_stored`** in `<data folder>/claude-cli/projects/<number of the New song window's song>/provider/claude-cli/started.jsonl`:

| Field | Value |
|---|---|
| `schema` | `mg.studio_cli_start/1` |
| `event` | `song_stored` |
| `id` | empty |
| `song` | the number of the stored song; no title, no path |
| `at` | time |

Readers of MG-5228 ignore it: it settles the start with an empty number, and no start has one.

| Claude Code records | Listed as |
|---|---|
| call record, not a stand-in | sent |
| start, no call record with its number, no `not_started` | cut off |
| start with `not_started`, or a stand-in | not listed |

| Claude API records | Listed as |
|---|---|
| `open` with `close` | sent |
| `open` without `close` | cut off |
| `mock` true | not listed |
