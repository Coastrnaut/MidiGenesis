# Research: MG-3816

## R1 How an approval is recorded

- **Decision**: A version counts as an approved take when its recorded operation is `approval`, or when a `promote`
  decision names it as its result.
- **Rationale**: `DocumentBridge::approve`, partial acceptance, the workbench and the candidate flow all store the
  operation `approval`, but only some of them write a decision; a promotion is stored as a merge with a `promote` decision.
- **Alternatives considered**: Decisions only: misses the takes approved from the composer and the workbench.

## R2 Which comparison

- **Decision**: `orch::diffNotes` for the notes, `ws::diffEnvelopes` for the other kinds of change.
- **Rationale**: The first is the tested exact note comparison of MG-498 with readable lines; both exist.
- **Alternatives considered**: `VersionDiff::summary()` alone: counts only, no bar and beat.

## R3 Where it runs

- **Decision**: In the document's open, after the scan and only when the scan needs attention, before the question.
- **Rationale**: The scan also runs at every normal open, which must not get slower (MG-551).
- **Alternatives considered**: Inside `scanRecovery`: it would run twice for a recovery and pull the note diff into it.
