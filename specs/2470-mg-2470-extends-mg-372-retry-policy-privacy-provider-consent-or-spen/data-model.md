# Data model: MG-2470 Take history (read model only, no storage change)

## TakeRow
| field | source | rule |
|---|---|---|
| take | position in the journal's `retry_of` chain | 1-based within its chain; equals RetryPolicy::attemptNumber |
| attempt | AttemptRecord.id | opaque id |
| outcome | classifyOutcome(attempt, entry, hasCandidate) | outcomeName vocabulary |
| failureClass | last attempt.retry_decision event | failureClassName or "not recorded" |
| decision | same event | retryActionName or "not recorded" |
| countedMicros | countedMicros(attempt, entry) / ledger charge | >= 0, or null when the ledger has no price |
| retryOf | JournalEntry.retryOf | absent for take 1 |
| retriedBy | "automatic" / resolvedBy label / "not recorded" | never a credential |
| candidate | candidateForAttempt | at most one per chain |

## TakeChain
- takes (oldest first), candidate (optional), proposal (pending|approved|rejected|stale|superseded|"not recorded"),
  problem ("" | `ws.take_history.inconsistent` | `ws.take_history.damaged_chain`; then no candidate is named).

## TakeHistory
- task id, role, chains (<= 100, by first take), truncated (count left out).
- `tasksWithTakes`: task id, role and number of takes of every task that made a request (FR-014).

Validation: unknown task -> `ws.take_history.not_found`. Reading writes nothing.
