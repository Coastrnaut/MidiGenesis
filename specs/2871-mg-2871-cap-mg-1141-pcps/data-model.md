# Data model: MG-2871

## ReplyFacts (input)
role, material (`plan` | `role_tool_call` | `role_answer`; none = not given), httpStatus, stopReason (`end_turn` | `max_tokens` |
`model_context_window_exceeded` | `refusal` | other), toolCall (the reply holds a tool call),
usageReported, outputTokens, reasoningTokens, visibleChars, candidateCount (-1 = not a candidate reply), parseableNotes,
musicValid (for a complete reply), lineageId.

## RoleDiagnosis
status (`delivered` | `delivered_partial` | `no_answer` | `no_viable_candidate`), material (`none` unless cut off), cause
(`none` | `output_limit` | `reasoning_exhausted` | `context_exhausted` | `invalid_music` | `refusal` | `provider_error`), recoverable (bool), recoveredNotes (int).
A stored log line can also hold status `unknown` and cause `uncertain`: written by MG-4907 for a request whose arrival nobody knows, never a result of these rules.

Rules, in this order: not HTTP 200 → no_answer, provider_error, material none. Refusal → no_answer, cause refusal. visibleChars == 0 and no tool call →
no_answer, 0 notes, whatever the stop reason. candidateCount == 0 → no_viable_candidate. Cut off (max_tokens or model_context_window_exceeded):
delivered_partial, recoverable = parseableNotes > 0. Cause for a cut-off reply: context_exhausted at the context window; reasoning_exhausted when
visibleChars == 0, no tool call, usage reported and reasoning*10 >= output*9 (output > 0), else output_limit. A complete reply with musicValid false →
cause invalid_music (status delivered). 

## BriefOutcome → batch report
briefId, routeOkPlan, reached: [ReplyFacts]. No route-ok plan → `no_candidate`, no role entries.
Report: briefs [{brief, status, roles: [{role, status, cause}]}], totals per status.

## FallbackRecord
role, supply (`notes` | `commentary_only` | `none`), source (`pinned_local_build` | `remote`), model (`unknown` when empty),
limits (`not reported` when 0).

## StageFacts → StageLine
stage (`no_answer_truncation`, `repair`, `model_accepted_plan`, `offline_fallback`, `stored_result`), happened, model, tokens
(-1 = not reported). Lines in that fixed order, only stages that happened.
Reasoning share: `reasoning <r> of <o> output tokens (<floor %>%), limit <L>`; `not reported` when o == 0; limit `not reported`
when 0.
