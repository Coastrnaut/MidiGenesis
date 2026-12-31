# Research: MG-3020

## R1 State rule
- Decision: accepted = `windowAccepted(w)`; attempted as soon as one request was sent: a request record of the window, an attempt with an answer, a tool call or a failure on the wire, or `real.uncertain`; otherwise never_attempted. Offline (native) windows name the source "offline engine"; they are accepted when merged, never_attempted when the run ended before their turn, else attempted.
- Rationale: an attempt can hold several requests and keeps only its last failure, so `beforeSending` alone hides a sent request whose repair was refused (research, 2026-12-31).
- Alternatives: derive from `windowClass` == not_sent (misses an attempted window that later ran out of budget during repair).

## R2 Reason
- Decision: `time_stop` when the key is in `TimeStop::remaining` or the shared time ran out; else `budget` for BudgetExhausted; `cancel` for JobOutcome::Cancelled, except a song that stopped; `halt` for the run's own stops (codes `real.*` and `budget.*`), a song that stopped and a window whose turn never came; else `before_sending`.

## R3 Source response
- Decision: requests grouped by `RequestRecord::window`; for an accepted window the request whose answer was merged, else the last one in send order; fields request_id, text_sha256, stop_reason, failure_code. No records for a sent window -> `{"recorded": false}`.

## R4 Summary
- Decision: per row `attempt_states: {accepted, attempted, never_attempted}` when there are outcomes and every one has `attempt_state`; otherwise `"not_recorded"`. Schema id unchanged (additive).

## R5 Where a person sees the states
- Decision: in the answers of `midigenesis_ws compose` and `song.compose_draft`, from `windowOutcomesJson`, and as lines from `windowStateLines`.
- Rationale: the record of the test tool is no product; one function for record and answer can't say two things.
- Alternatives: a new command that reads the record; rejected, the product writes no such record.

## R6 A window with nothing to play
- Decision: it stays in the list with `nothing_planned: true`; the text counts it apart.
- Rationale: called accepted without a word it would look like written music; left out, the counts would not match the plan.
