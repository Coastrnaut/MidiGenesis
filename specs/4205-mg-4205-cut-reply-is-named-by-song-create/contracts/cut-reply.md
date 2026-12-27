# Contract: cut replies and fenced replies on the studio provider path

## `studio song create --provider mock:FILE ... --until plan`

- Reply with stop reason `max_tokens` (any text): exit 10, error code `studio.provider.reply_cut`, message
  "the reply was cut at the output limit (stop reason max_tokens, N bytes received) and was not used; ...".
  Error result: `received` {text, bytes, sha256, stop_reason, turn}, `replies` [...], `calls` 1, `fallback.used` false.
  No plan is accepted; the message says the text is not kept in the song and to save the output to keep it; the flow
  record keeps `replies` and `cut_reply` {cut, stop_reason, bytes, sha256, turn} without the text.
- Same with `--fallback offline`: exit 0, `fallback.used` true, `fallback.reason`
  `the plan request failed (studio.provider.reply_cut)`, a warning, `plan.source` `offline_fallback`, `received` kept in
  the result.
- Reply with stop reason `end_turn`: as today; `plan.replies` = [{turn 0, stop_reason `end_turn`, fence_removed false}].
- Correct plan in exactly one fence: as a bare plan; `plan.replies[0].fence_removed` true.
- Plan with prose around the fence, or two fences: exit 10, `studio.provider.malformed_reply`, as today.

## `studio provider send --provider mock:FILE --prompt TEXT [--out FILE]`

- Reply with stop reason `max_tokens`: exit 10, `studio.provider.reply_cut`; error result `received` {..., turn 0},
  `stop_reason`; run file outcome `cut`, `cut` true, `stop_reason`, `received_bytes`, `received_sha256`, no text.
- Normal reply: as today plus `stop_reason` (and `fence_removed`) in the result and the run file.

## Without `--json` (both commands, FR-007)

- Standard error: `error: studio.provider.reply_cut: ...` as above, without the text.
- Standard output, exactly:

  ```text
  ----- start of the cut-off reply: not complete, not used (stop reason max_tokens, N bytes, SHA-256 H) -----
  <the text as received>
  ----- end of the cut-off reply: it is not stored in the song -----
  ```

- 0 bytes: one line `----- cut-off reply without any text (stop reason max_tokens, 0 bytes, SHA-256 H) -----`.
- `response.truncated`: no block; the message ends `The provider returned no text of the cut reply`.
- A later error of the same command (for example `studio.output.exists` after the offline plan): the same block, and with
  `--json` `received` in the error result; the exit code is that of the later error. An unexpected failure inside the
  program (an exception, `studio.internal`) is not covered yet: the text is lost there (MG-4363).
- Any other error: standard output stays empty, as before.
- A command that succeeds with `--fallback offline` prints its result as before, with `received` in it, and one more
  warning says that the plan reply was cut off and not used.

## Every caller of the dispatch (album bible included)

- A cut reply is refused with `studio.provider.reply_cut`; nothing is resent, continued or sent elsewhere; the attempt
  is settled as completed (the reply was delivered).
