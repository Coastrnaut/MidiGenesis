# Data model: No request without a record of its end

## Kept line (in the program only)

| Field | Meaning |
|---|---|
| record file | the `calls.jsonl` it belongs to |
| line | the whole line, with its call number |

States: kept, then saved (once) or let go (the record there doesn't know the call).

## Start record: `<data folder>/projects/<song>/provider/claude-cli/started.jsonl`, schema `mg.studio_cli_start/1`

| Event | Fields | When |
|---|---|---|
| `start` | `id` (24 hex digits), `call_number`, `verb`, `model`, `cli_version`, `outbound_sha256`, `mock`, `no_stored_song` (only when true), `at` | directly before the call is counted and Claude Code is started |
| `not_started` | `id`, `at` | the counter or the proof budget refused after the start record |
| `told` | `id`, `at` | the person closed the notice that named it |

Never the text, an answer, a path or a login.

The call record `mg.studio_cli_call/1` gets `start_id`: the `id` of its start. Records without it are older and are left alone.

A start is **open** when no `not_started`, no `told` and no call record with its `start_id` exists, and its lock is free.
