# Data model: MG-4619

## Parsed Claude Code reply (`StructuredResponse` + `CliStreamRecord`)

| Field | Before | After |
|---|---|---|
| `stopReasonRaw` | "end_turn" when none was reported | "" when none was reported (FR-001) |
| `stopReason` | `EndTurn` when none was reported | `None` when none was reported |
| `stopReasonInferred` (record) | true when inferred | unchanged meaning: true when nothing was reported |
| `ok` for success + empty text, no tool calls, stop not max_tokens or context window | true | false, failure `cli.empty_reply` / `MalformedResponse`, not retryable (FR-002); an empty reply stopped at a limit stays ok with that stop |

"Not reported" means `stopReasonRaw` is empty. `Unknown` means a value was reported that we don't know.

## `VerbSendResult` (src/gui/ai_verb_transport.h)

New fields: `std::string stopReasonRaw` ("" when not reported) and `bool stopReasonInferred`. The rules (FR-004, FR-005):

| Provider result | ok | failureCode | reply |
|---|---|---|---|
| ok, MaxTokens or ContextWindowExceeded | false | `route.cli.reply_cut_off` | the text that came (shown, never applied) |
| failure `cli.empty_reply` | false | `route.cli.reply_empty` | "" |
| ok, any other stop or not reported | true | "" | text |

## `VerbCheck` (include/midigenesis/ai/verbs.h)

New `bool cutOff`: Create, set when the read chart has no END OF SONG line or a fatal reading (FR-007).

## `chartpatch::Dispatch` (include/midigenesis/orchestration/chart_patch.h)

New `bool stopReported = true`. It is false when the reply came with no stop reason (FR-008). The default keeps every other
transport unchanged.

## Studio call record `mg.studio_cli_call/1` (calls.jsonl)

New keys, always present: `stop_reason` (string, raw, "" when not reported) and `stop_reason_inferred` (bool).
`failure_code` is `route.cli.reply_cut_off` for an ok reply stopped at max_tokens/context, and `cli.empty_reply` for an empty
one. The schema version stays `/1`: keys are only added, and readers ignore keys they don't know.

## Proof E run

New outcome `cut_off` with code `proof_e.reply_cut_off` (FR-007). `songOnDraft` stays false and `sends` stays 1. A repair
attempt refusal gets the new code `chart.repair.reply_cut_off` (FR-008); the attempt's status is `refused` and the draft head is
unchanged.

## Factory outcome

New `StreamFacts.stopReasonInferred` (bool, from the cell's raw stream). New path into the existing class `truncated` / state `held` for a reply whose stream reported no ending and no END OF SONG line, with
next text T6 (FR-010).
