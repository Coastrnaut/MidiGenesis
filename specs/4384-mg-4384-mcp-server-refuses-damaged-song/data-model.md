# Data model: MG-4384

| Item | Fields | Notes |
|---|---|---|
| Save state of the opened song | ok, or an error {code, message} from the check | held by the server; renewed before each song-writing tool; not stored |
| song.info reply | as today, plus `saving_stopped` {`code`, `message`} only when the state is not ok | `read_only` stays the service's own flag |
| Start-up line (error stream) | `ready (stdio; song workspace read-only (saving stopped: CODE: message))` when the check fails | otherwise unchanged |

State changes: ok -> stopped when a check fails (at start or before a write); stopped -> ok when a later check passes (the
same rule as `midigenesis_ws`, which checks on each command).
