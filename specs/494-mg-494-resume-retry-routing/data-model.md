# Data model: MG-494 Resume/retry routing

No schema change. All records use existing tables.

## Durable tool loop records (`events`, subject = task id)

Payload JSON always carries `"loop"` (loop id, 1..48 of `[a-z0-9_-]`). Content lives in blobs of kind `response`
(local only; never logged or sent elsewhere).

| kind | payload fields | written |
|---|---|---|
| `toolloop.started` | loop, request_digest (sha256 of the canonical initial request + tool definitions), tools (provider names), max_iterations | once, at first open |
| `toolloop.turn_dispatched` | loop, turn (1-based), send (1 = first send, 2 = re-send after a resolved unknown), ledger_attempt? | before every provider send |
| `toolloop.turn_answered` | loop, turn, answer (blob hash), stop_reason, usage_known, ledger_attempt? | after a successful response, before any tool |
| `toolloop.turn_failed` | loop, turn, code, kind | after a failed response |
| `toolloop.tool_started` | loop, turn, tool_use_id, tool | before a handler runs |
| `toolloop.tool_result` | loop, turn, tool_use_id, tool, result (blob hash), is_error, origin (`ran` / `lost`) | after a handler (or the lost substitute) |
| `toolloop.turn_resolved` | loop, turn, choice (`retry` / `abandon`), actor, acknowledged | person's decision on an unknown turn |
| `toolloop.finished` | loop, ok, code, turns | when the loop ends (success or failure) |

Answer blob: `{"schema":"mg.toolloop.answer/1","text","tool_calls":[{"id","name","input"}],"stop_reason","stop_reason_raw","model","usage":{...}}`.
Tool result blob: `{"schema":"mg.toolloop.result/1","content","is_error"}`.

### Turn state (derived, per turn)

`dispatched` (dispatch without answer/failure) -> on reopen **unknown**; `answered`; `failed`; `resolved_retry` (an
unknown turn whose person chose retry: the next send is allowed once, `send` = 2); `resolved_abandon` (loop ends failed
`toolloop.abandoned`).

### Loop status (derived)

`not_started` | `in_progress` (resumable without decision) | `decision_needed` (an unknown turn) | `finished_ok` |
`finished_failed`.

Validation: one `started` per loop id and task; resume with a different request digest -> `ws.toolloop.changed`;
corrupt or missing blob -> `ws.toolloop.integrity`; turn numbers contiguous.

## Linked reservation

`ProviderAttemptRecord` (reserved) + `JournalEntry.providerAttempt` = that id, `AttemptRecord.reservedBudgetMicros` = 0.
Adoption by the chain: reserved -> dispatched -> settled through the same port; checked role and profile match.

## Budget renewal (`provider_budgets` + `events`)

New session budget (new label, explicit limits) and role budgets copied with their limits; event `budget.renewed`,
subject = new session budget id, payload `{from, to, actor, limits}`. Old period unchanged.

## Provider switch

MG-360 `task.assignment` event (new version, actor user, reason "resume: provider switch; consent confirmed" or
"resume: continue offline"). Refused while the task has an unknown journal attempt or a loop in `decision_needed`.

## Resume overview item

`{kind: request|pause|tool_loop, task?, id, state, billable?, choices[], explanation}` - computed, never stored.
