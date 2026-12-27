# Contract: recorded provider notice (MG-4128)

`midigenesis_ws info DIR [--json]` adds one text line `provider  <message>` when the state is not none, and the JSON key
`recorded_provider`: `{"state": "...", "kind": "...", "origin": "...", "model": "...", "id": "...", "code": "...",
"message": "..."}` (null when none). `midigenesis_ws restore FILE.mgarchive --into DIR [--json]` adds the same line and key.
The command line never reads this computer's profiles, so its state is `recorded`, `unreadable` or (key null) none.
Exit codes are unchanged.

Studio: notice key `song.provider`, severity warning, source provider; title "The song's provider is not set up here"
or "The song's provider choice cannot be read"; body = message.
