# Research: MG-3028

## R1 Cancel signal
- Decision: a caller callback `cancelRequested` asked in the per-job start wrapper, before the time check; on true, `shared.cancel()` and the error `orch.parallel.cancelled`.
- Rationale: the budget is created inside runFullSongWorkflow, so the caller cannot reach `SharedBudget::cancel` itself; the wrapper is the same place the time limit is checked, so "stops before the next part" holds the same way.
- Alternative: pass a SharedBudget in; rejected (changes the options of every caller).

## R2 Record
- Decision: `using CancelStop = TimeStop;` stored as `std::optional<CancelStop> cancelStop`; missing = windows with outcome Cancelled; complete = sections whose every window is Merged or Analysis (the time-stop rule).
- Rationale: same reader shape; separate key keeps time-stop bytes.

## R3 Review
- Decision: skip the review after a cancel with `critiqueStop = "skipped_cancel"` and detail "the review stage did not run: the compose was cancelled"; a time stop keeps its own text.
