# Contract: cut replies and fenced replies on the studio provider path

## `studio song create --provider mock:FILE ... --until plan`

- Reply with stop reason `max_tokens` (any text): exit 10, error code `studio.provider.reply_cut`, message
  "the reply was cut at the output limit (stop reason max_tokens, N bytes received) and was not used; ...".
  Error result: `received` {text, bytes, sha256, stop_reason, turn}, `replies` [...], `calls` 1, `fallback.used` false.
  No plan is accepted; the message says the text is not kept in the song and to save the result to keep it; the flow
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

## Every caller of the dispatch (album bible included)

- A cut reply is refused with `studio.provider.reply_cut`; nothing is resent, continued or sent elsewhere; the attempt
  is settled as completed (the reply was delivered).
