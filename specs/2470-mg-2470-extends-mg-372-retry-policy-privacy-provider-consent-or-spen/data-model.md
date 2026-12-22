# Data model: MG-2470 Take history (read model only, no storage change)

## TakeRow
| field | source | rule |
|---|---|---|
| number | RetryPolicy::attemptNumber | 1-based within its chain |
| attempt | AttemptRecord.id | opaque id |
| outcome | classifyOutcome(attempt, entry, hasCandidate) | outcomeName vocabulary |
| failureClass | last attempt.retry_decision event | failureClassName or "not recorded" |
| decision | same event | retryActionName or "not recorded" |
| countedMicros | countedMicros(attempt, entry) / ledger charge | >= 0 |
| retryOf | JournalEntry.retryOf | absent for take 1 |
| retriedBy | "automatic" / resolvedBy label / "not recorded" | never a credential |
| candidate | candidateForAttempt | at most one per chain |

## TakeChain
- takes (oldest first), candidate (optional), proposalState (pending|approved|rejected|stale|superseded|"not recorded"),
  inconsistent (bool, code `ws.take_history.inconsistent`).

## TakeHistory
- task id, role, chains (<= 100, by first take), truncated (count left out), damaged chains (code
  `ws.take_history.damaged_chain` when `chain()` returns ws.retry.chain).

Validation: unknown task -> `ws.take_history.not_found`. Reading writes nothing.
