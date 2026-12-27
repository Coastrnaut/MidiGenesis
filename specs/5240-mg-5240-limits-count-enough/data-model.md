# Data model: Cost limits count enough

Nothing stored changes: no file format, no database version, no setting.

## Cost decision (existing: `KeyRingCost`)

| Value | Meaning | Booked in the window, verb and key limits |
|---|---|---|
| `Release` | nothing was run | 0 |
| `KeepReserved` | it isn't known what was run | worst case |
| `ChargeWorst` | answered, no usage given | worst case |

Input: the failure's kind, code, HTTP status and the mark `knownFree`. A refusal is `Release` only with a status of this closed list:

| Status | `knownFree` | not marked |
|---|---|---|
| 401, 402, 403, 404, 413, 429 | `Release` | `Release` |
| 400 | `Release` | `Release` only for the kind spend limit; otherwise `KeepReserved` |
| every other status | `KeepReserved` | `KeepReserved` |

The kinds "timed out" and "overloaded" are `KeepReserved` with every status. So is every failure whose `usage` names at least one token.

## Failure (existing: `ProviderFailure`)

| Field | Rule |
|---|---|
| `knownFree` (new, last, default false) | true only when the service is known not to bill the failure: a status 400 from `https://api.anthropic.com`; a status 400 from another address that says "too long" and whose code is `context_length_exceeded` or whose words name the context; an `errored` result of a batch sent to `https://api.anthropic.com`, never a cancelled or expired one. In memory only |
| `usage` (new, last) | the counts in the body of an error, or those of a whole answer that the program refuses; `reported` is always false, so they only count when they are above the worst case. In memory only: not sent, not logged, not stored by itself |

## Verb limit (existing: `SettleOutcome` of the journal)

| Failure | Outcome today | Outcome now |
|---|---|---|
| rate limit, status 429 | `RateLimited` (0) | same |
| spend limit, status 400, 402, 403 or 429 | `SpendRefused` (0, key marked) | same |
| rate or spend limit without a status, or with any status outside the closed list | `RateLimited` or `SpendRefused` (0) | `Uncertain` (worst case) |
| spend limit of the key ring itself, before sending | `SpendRefused` (0) | same |
| refused before sending, or cancelled before sending | `NotSent` (0) | same |
| "too long" with status 400 or 413 | `Uncertain` (worst case) | `NotSent` (0) |
| "too long" from the length check of a compatible address, no status | `Uncertain` | same (exception 2 of FR-002) |
| credential, permission or "not found" error without a status, inside a started answer | `NotSent` (0) | `Uncertain` (worst case) |
| refusal with a status of the closed list | `NotSent` (0) | same |
| refusal with 409, 422, 499 or another status, or a plain 400 from a compatible address | `NotSent` (0) | `Uncertain` (worst case) |
| everything else | `Uncertain` | same |
| spend limit with reported usage | `SpendRefused` (0) | `Uncertain`, or `Charged` when the usage costs more than the worst case |

The words the person reads are chosen by the failure, not by the outcome, so they stay; the route also stops after a spend limit as today. One difference: after a spend limit
inside a started answer the journal doesn't mark the key as refused. After a restart the next request can go out, and the service then refuses it with a status.
The call appears in the existing list of calls without a known outcome, with that list's words; the person can close it there as today.

## Submission of a batch (existing: `BatchSubmitReply::Outcome`)

| Answer to the submission | Outcome today | Outcome now |
|---|---|---|
| nothing left the computer | `Refused` (nothing booked) | same |
| status for which the cost decision is `Release` | `Refused` | same |
| any other status from 400 to 499 except 408, and a plain 400 from a compatible address | `Refused` | `Unknown` (worst case of the batch, not submitted again by itself) |
| 408, 500 and above, lost answer, no batch id | `Unknown` | same |

## Times of a cost record (existing: `at` in calls.jsonl and in the decisions file)

The format stays. Only the rule for the value is new; it is in [contracts/cost-decision.md](contracts/cost-decision.md). Today both are the plain clock. Lines written earlier stay as they are. A time with more than 15 digits isn't a time of a computer clock and isn't used for the decision; its call then stays named as missing, as today.

## Usage (existing: `TokenUsage`)

`reported` is true for a compatible answer only when the input count is a whole number of 1 or more and the output count one of 0 or more. In Claude's format the new input, the cache written and the cache read together must be 1 or more. With `reported` false the counts are no final numbers. A good one is kept (the other is 0) and is used for one thing only:

- input tokens = the larger of the estimate and the good input counts (cache counts included, where a service has them);
- output tokens = the larger of the output limit and the good output count;
- amount = the larger of the worst case and these tokens at the price asked for. Without a price it is unknown.

So the amount is the worst case, or more. After an ending that costs nothing it isn't used. The window, the song's record, the verb limit, the key limit, the request's cost record and the booking of a batch all take it from one function, which gets the reserved tokens and the counts. The cost is shown as unknown, as in ruling 455.

The song's record keeps the reservation of a request, and a reservation can't be raised afterwards. So only when a good count is above its part, the higher worst case is written there as the use of that attempt. The attempt then shows as "used more than reserved", and its tokens look like counts of the service, although one of the two is an estimate. The limits are right in both cases.

`reasoningReported` is true only for a whole number of 0 or more.

## Returned answer (existing: `ChatTurn`)

| Field | Rule |
|---|---|
| `contentBlocks` | unchanged |
| `answerTokens` (new, default 0) | set by the tool loop together with `contentBlocks`: the reported output tokens, or the request's output limit when none were reported. In memory only: not sent, not hashed, not logged, not stored |

Estimate of the input: as today, plus for each turn with kept blocks the missing part up to the larger of `answerTokens` and the byte estimate with the thinking blocks.
