# Research: MG-3028

## R1 Cancel signal
- Decision: a caller callback `cancelRequested` asked in the per-job start wrapper, before the time check; on true, the error `orch.parallel.cancelled`. The shared budget is not cancelled, so that a part already sent can finish with its repairs.
- Rationale: the budget is created inside runFullSongWorkflow, so the caller cannot reach `SharedBudget::cancel` itself; the wrapper is the same place the time limit is checked, so "stops before the next part" holds the same way.
- Alternative: pass a SharedBudget in; rejected (changes the options of every caller).

## R2 Record
- Decision: `using CancelStop = TimeStop;` stored as `std::optional<CancelStop> cancelStop`; missing = windows with outcome Cancelled; complete = sections whose every window is Merged or Analysis (the time-stop rule).
- Rationale: same reader shape; separate key keeps time-stop bytes.

## R3 Review
- Decision: skip the review after a cancel with `critiqueStop = "skipped_cancel"` and detail "the review stage did not run: the compose was cancelled"; a time stop keeps its own text.

## R4 The key in the command
- Decision: `platform::StopKey`, as in a factory batch: the first press sets the cancel check, the second ends the program.
- Rationale: one habit for both commands; the parts already stored are safe in either case.

## R5 The cancel in the tool
- Decision: the host reads ahead between two parts, without waiting, and looks for `notifications/cancelled` with the running request's id; every message keeps its place.
- Rationale: the host answers one message at a time on one thread; the cancel would otherwise be read after the answer.
- Alternatives: a second thread for reading; rejected, two threads would share the input and the log for one question between two parts.
- The answer is sent although the protocol lets a server leave it out: only there does the client learn the drafts and the missing parts.
- Limit: 64 reads for one question and four times the largest message in waiting; beyond that a client waits as before.
