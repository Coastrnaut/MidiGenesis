# Research: MG-3020

## R1 State rule
- Decision: accepted = `windowAccepted(w)`; an uncertain window (real.uncertain) is always attempted; never_attempted = not accepted, not uncertain, and no attempt with `!beforeSending` (no attempts at all included); otherwise attempted. Offline (native) windows are accepted or, if not merged, attempted with source "offline engine".
- Rationale: `beforeSending` already marks failures before the transport (MG-1134); `windowClass` maps budget/cancel to not_sent the same way.
- Alternatives: derive from `windowClass` == not_sent (misses an attempted window that later ran out of budget during repair).

## R2 Reason
- Decision: `time_stop` when the key is in `TimeStop::remaining`; else `cancel` for JobOutcome::Cancelled; `budget` for BudgetExhausted; `halt` when the last attempt's failure code names a halt, cap, gate or deadline (codes starting `real.halt`, `real.cap`, `real.gate`, `real.deadline`); else `before_sending`.

## R3 Source response
- Decision: requests grouped by `RequestRecord::window`; the last one in send order; fields request_id, text_sha256, stop_reason, failure_code. No records for a sent window -> `{"recorded": false}`.

## R4 Summary
- Decision: per row `attempt_states: {accepted, attempted, never_attempted}` when every outcome has `attempt_state`; otherwise `"not_recorded"`. Schema id unchanged (additive).
