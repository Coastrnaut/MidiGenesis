# Contract: midigenesis_ws_mcp on a damaged song

`midigenesis_ws_mcp --workspace DIR (--grant-propose | --grant-merge BRANCH)`

- Start: the check runs once, after the lock and before the first request. When it fails the server still starts; the
  start-up line on the error stream ends `read-only (saving stopped: ws.health.corrupt: <words>))`.
- Song-writing tools (`song.propose`, `song.propose_change`, `song.compose_draft`, `song.merge`, `song.promote`): before
  each call the check runs again; when it fails the reply is an error result, text `<code>: <words>. Nothing was run.`, where
  `<code>: <words>` is the text `midigenesis_ws command` prints after `error: ` for the same song.
- Reading tools (`song.info`, `song.read`, `song.history`, `song.export`, other read-class tools): answer as usual.
  `song.info` adds `"saving_stopped": {"code": "...", "message": "..."}` while the state is not ok.
- Undamaged song: no change to any reply or line.
- Exit values unchanged.
