# Research: MG-1352

## R1 Record and request identity

- Decision: one wire log per song; requests in file order: a `dispatch` line opens a request, the next `result` line
  closes it; a `refused` line is a request stopped before its dispatch; a dispatch with no result before the end of the
  file (or before the next dispatch) is `uncertain`.
- Rationale: tests/tools/real_validation.cpp writes `refused` (cap and limit refusals, lines 1086..1173) without a
  dispatch, `dispatch` then `result` around every send (1208..1293). Other events (`backend`, `key_ring`, `usage_stop`,
  `replay_refused`, `uncertain_not_resent`) are not requests and are ignored; `replay_refused` and `uncertain_not_resent`
  are counted in notes.

## R2 Content refusal

- Decision: `content_refusal` iff the result's `stop_reason` is `refusal` (Claude) or `content_filter` (the
  OpenAI-compatible local route), the two raw values src/ai/provider/provider.cpp maps to StopReason::Refusal
  (parseStopReason line 49, stopReasonFromFinishReason line 59). HTTP status, failure kind and code never decide it.
- Alternatives: failure kind `refusal` alone (rejected: the tool loop reports a refusal both ways, and a kind without the
  stop reason is inconsistent; noted, classed `output_problem`); any non-200 (the planted fault; rejected).

## R3 Other classes

- `output_problem`: `failure_code` `response.truncated`; `failure_kind` `malformed_response` or `context_exhausted`;
  stop reason `max_tokens` or `model_context_window_exceeded` (or `length`) on an answered request; a stop reason outside the known
  list (`end_turn`, `max_tokens`, `stop_sequence`, `tool_use`, `pause_turn`, `refusal`, `model_context_window_exceeded`,
  `stop`, `length`, `tool_calls`, `function_call`, `content_filter`).
- An empty `stop_reason` is normal on a failed result and is not "unknown"; on an `ok` result it is `output_problem`
  (note `empty_stop_reason`). The truncation code arrives with kind `limit_exceeded` (src/ai/provider/resilience.cpp:170),
  so the code is checked before the kind.
- `not_sent`: a `refused` line, or a result with `failed_before_sending` true.
- `provider_failure`: every other failed result that was sent; the report counts each `failure_kind` inside it.
- `answered`: `ok` true with a known non-refusal, non-limit stop reason.

## R4 Song outcome and the halt check

- Decision: outcome by priority `stopped_by_refusal` > `repair_route` > `provider_failure` > `uncertain` > `completed`;
  fail exit 5 `evidence.refusal.sent_after_refusal` when a `dispatch` line follows a content refusal in the same log.
- Rationale: the client halts after a refusal or an unknown stop reason (real_validation.cpp:1297..1304), so a later
  dispatch would mean the stop did not happen. The client also halts after a malformed answer; whether such answers
  should get a repair turn instead is a research question for the paid lanes, so the outcome is named `repair_route`
  (eligible for repair) without claiming a repair was sent.

## R5 Old route

- Decision: a result line without the `stop_reason` field refuses the file (exit 7 `evidence.refusal.no_stop_reason`).
  The field has been written since MG-1080; older logs are not classified.
