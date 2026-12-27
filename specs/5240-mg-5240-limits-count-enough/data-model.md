# Data model: Cost limits count enough

Nothing stored changes: no file format, no database version, no setting.

## Cost decision (existing: `KeyRingCost`)

| Value | Meaning | Booked in the window, verb and key limits |
|---|---|---|
| `Release` | nothing was run | 0 |
| `KeepReserved` | it isn't known what was run | worst case |
| `ChargeWorst` | answered, no usage given | worst case |

Input: the failure's kind, code and HTTP status. New condition: a refusal is `Release` only with a status from 400 to 499 that is neither 408 nor 499.

## Verb limit (existing: `SettleOutcome` of the journal)

| Failure | Outcome today | Outcome now |
|---|---|---|
| rate limit, status 429 | `RateLimited` (0) | same |
| spend limit, status 400, 402 or 429 | `SpendRefused` (0, key marked) | same |
| rate or spend limit without a status, or with 500 or above | `RateLimited` or `SpendRefused` (0) | `Uncertain` (worst case) |
| spend limit of the key ring itself, before sending | `SpendRefused` (0) | same |
| refused before sending | `NotSent` (0) | same |
| other 4xx refusals | `NotSent` (0) | same; 499 becomes `Uncertain` |
| everything else | `Uncertain` | same |

The words the person reads are chosen by the failure, not by the outcome, so they stay; the route also stops after a spend limit as today. One difference: after a spend limit
inside a started answer the journal doesn't mark the key as refused. After a restart the next request can go out, and the service then refuses it with a status.
The call appears in the existing list of calls without a known outcome, with that list's words; the person can close it there as today.

## Usage (existing: `TokenUsage`)

`reported` is true for a compatible answer only when the input count is a whole number of 1 or more and the output count one of 0 or more. With `reported` false no reader uses the counts.

## Returned answer (existing: `ChatTurn`)

| Field | Rule |
|---|---|
| `contentBlocks` | unchanged |
| `answerTokens` (new, default 0) | set by the tool loop together with `contentBlocks`: the reported output tokens, or the request's output limit when none were reported. In memory only: not sent, not hashed, not logged, not stored |

Estimate of the input: as today, plus for each turn with kept blocks the missing part up to the larger of `answerTokens` and the byte estimate with the thinking blocks.
