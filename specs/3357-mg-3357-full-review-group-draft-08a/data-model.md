# Data model: limit_stop

- `message`: "the compose stopped short: N parts reached a limit (output limit: a, tool-step limit: b); every other
  part is kept; compose the listed parts again to finish"
- `last_verified_draft`: {`branch`, `revision`, `hash`} = the compose's final draft before review
- `kept_windows`: merged windows
- `unfinished`: [{`section` (from 0, as time_stop), `track`, `from_bar`, `to_bar`, `stage`, `key`, `reason`}] plan order
- `reason`: `output_limit` | `tool_step_limit`
- Event: kind `compose.limit_stop`, subject the final revision id, payload the record (`unfinished_dropped` when cut to
  16 KiB).
