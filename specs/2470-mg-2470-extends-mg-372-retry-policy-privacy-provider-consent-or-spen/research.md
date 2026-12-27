# Research: MG-2470 Take history

## R1 Where do the takes come from?
- Decision: `WorkspaceStore::task` -> `attemptsForSession(task.session)` filtered by `task`, then `journalEntry` for
  `retryOf`, grouped into chains by following `retryOf` inside the one read; the test checks the numbers against
  `RetryPolicy::attemptNumber`.
- Rationale: these are the MG-340/341/372 rows; no new storage. `attemptsForSession` is oldest first.
- Alternatives: a new `attemptsForTask` store method (rejected: changes the storage port and both adapters for a read).

## R2 Where do decision and actor come from?
- Decision: `eventsFor(attempt)`; the last `attempt.retry_decision` payload gives the action (`retryActionName`) and
  class (`failureClassName`); `JournalEntry::resolvedBy` gives the person for explicit retries; a successor whose
  predecessor's decision is `retry_now` is "automatic". Missing event -> "not recorded" (FR-008).
- Alternatives: re-classifying the stored failure (rejected: could disagree with what was decided).

## R3 Counted cost
- Decision: `countedMicros(AttemptRecord, optional<JournalEntry>)` from request_journal.h; for attempts linked to a
  provider ledger attempt, the ledger row's charge as the journal's `budgetUsage` does, so the sum matches SC-002; a ledger row
  without a price is shown as unknown.
- Alternatives: own arithmetic (rejected: would drift from the accounting rule).

## R4 Candidate and proposal
- Decision: `candidateForAttempt` per take; proposal state from `proposals(nullopt, limit)` matched by candidate id.
  More than one candidate in a chain -> `ws.take_history.inconsistent` (FR-005), no candidate presented.
- Alternatives: `availableProposals` (rejected: pending only, cannot show accepted/rejected).

## R5 "Nothing applied before acceptance"
- Decision: asserted by the test (branch heads before and after the retried run are equal until the proposal is
  accepted through the existing decision path), not by the reader, which never writes.

## R6 Planted faults (tasks.md names them)
- F1 MG-372 reverted: successor intents recorded without `retryOf` -> the chain shows separate one-take chains -> ac01 fails.
- F2 a receipt recorded for a failed take too -> inconsistent report expected.
- F3 a reader that writes (event appended) -> content hash check fails.
- F4 a secret prompt string in a payload -> must not appear in output.
