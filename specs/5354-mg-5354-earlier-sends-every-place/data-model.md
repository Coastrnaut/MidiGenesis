# Data model: Earlier sends from every place

**EarlierSend**: `at` (UTC to the second, as text), `to` (AI and model), `cutOff` (no end is recorded: it may have been sent).

**EarlierSends**: `otherStudios` (the command line: studios with `--profile` weren't read), `sends` (oldest first), `damagedLines` (count over all records), `unread` (names of the places that can't be read, in the order of the contract), `noFolder` (the song has no folder).

**Line `song_stored`** in `<data folder>/claude-cli/projects/<number of the New song window's song>/provider/claude-cli/started.jsonl`:

| Field | Value |
|---|---|
| `schema` | `mg.studio_cli_start/1` |
| `event` | `song_stored` |
| `id` | empty |
| `song` | the number of the stored song; no title, no path |
| `at` | time |

Readers of MG-5228 ignore it: it settles the start with an empty number, and no start has one.

**List `stored-songs.jsonl`** in `<data folder>/claude-api/projects/<key of the New song window's song>/`: one line for each song stored from it, `schema` (`mg.studio_api_song/1`) and `song` (its number). It is written before
the mark `song-stored`, which names one song only and decides who is offered the unused answers. A song that only an earlier mark names is added when the next one is stored. A line that can't be read: a gap for every song.

| Claude Code records | Listed as |
|---|---|
| call record, not a stand-in | sent |
| start, no call record with its number, no `not_started` | cut off |
| start with `not_started`, or a stand-in | not listed |

| Claude API records | Listed as |
|---|---|
| `open` with `close` | sent |
| `open` without `close` | cut off |
| `open` whose reservation the cost record has as not sent | not listed |
| `close` or `answer` without `open`, or a request in the cost record that left and has no `open` | the record can't be read whole |
| `mock` true | not listed |
