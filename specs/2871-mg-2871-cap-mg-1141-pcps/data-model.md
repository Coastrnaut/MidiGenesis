# Data model: MG-2871

## ReplyFacts (input)
role, material (`plan` | `role_tool_call` | `role_answer`), httpStatus, stopReason (`end_turn` | `max_tokens` | other),
usageReported, outputTokens, reasoningTokens, visibleChars, candidateCount (-1 = not a candidate reply), parseableNotes,
musicValid (for a complete reply), lineageId.

## RoleDiagnosis
status (`delivered` | `delivered_partial` | `no_answer` | `no_viable_candidate`), material (`none` unless cut off), cause
(`none` | `output_limit` | `reasoning_exhausted` | `invalid_music`), recoverable (bool), recoveredNotes (int).

Rules: candidateCount == 0 → no_viable_candidate. Cut off (stopReason max_tokens): visibleChars == 0 → no_answer, 0 notes;
otherwise delivered_partial, recoverable = parseableNotes > 0. Cause for a cut-off reply: reasoning_exhausted when
visibleChars == 0 and reasoning*10 >= output*9 (output > 0), else output_limit. A complete reply with musicValid false →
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
