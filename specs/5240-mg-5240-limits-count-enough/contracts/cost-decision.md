# Contract: what is booked when no usage is given

One rule for the window limit, the verb limit, the key limit and the cost record.

| Case | Booked |
|---|---|
| Status 401, 402, 403, 404, 413 or 429, any address | 0 |
| Status 400 from Claude's own address | 0 |
| Status 400 from another address, recognised as a spend limit, or as "too long" by the code `context_length_exceeded` or words that name the context | 0 |
| Any other 400, and every other status from 400 to 499 (408, 409, 422, 424, 498, 499, unknown) | worst case |
| Kind "timed out" or "overloaded", any status | worst case |
| Status 500 or above, any kind | worst case |
| No error status, and the request may have left; an error inside a started answer, whatever it calls itself | worst case |
| Stopped by this program before sending | 0 |
| Exception 1: cancelled right before sending, at the key limit only | worst case |
| Exception 2: the length check of a compatible address, in all four places | worst case |
| `errored` item of a collected batch, Claude's own address | 0 |
| `errored` item of a collected batch, another address | by its status, as above |
| A whole batch isn't taken (ruling 458) | 0 when nothing left, or when a row above says 0 for the status; otherwise the worst case of the batch, and the batch counts as one that may have been taken |

Rules:

0. When two rows fit, the worst case wins; only the batch row goes before the others. An error whose body names at least one token, in a whole usage or not, keeps the worst case, or more by rule 3, also when a row says 0.
1. A failure kind the rule doesn't know is a compile error (existing guard), and at run time the worst case.
2. The usage of an answer always wins over this table. The usage in an error never lowers what is booked (ruling 462). An input count of 0 isn't a reported usage: input, cache written and cache read together must be at least 1.
2a. A whole answer that the program refuses (a broken tool call, for example) books the higher of the worst case and its counts, as in rule 3.
2b. An answer without its model's name, or of a model without a price, books the higher of the worst case and its usage at the price asked for; the window limit and the request's cost record book the same amount.
3. The worst case is the estimated input plus the output limit, at the price asked for; tokens and cost are booked. Each count that can be read and is above its part takes the part's place.
4. Each place books 0 exactly when this table says 0; the two exceptions are rows of it. A failure that isn't marked as free counts as one from "another address".
5. The estimate of a turn that goes back with thinking is never below the output tokens of the answer it came from.
6. What is booked as the worst case is an estimate. No text calls a limit exact.

## Times in a song's cost record (FR-014)

| Line | `at` |
|---|---|
| decision to start a new cost record | the latest of now, the decision before it, and the latest call that it counts + 1 ms |
| `open` line of a call | the later of now and the last decision about the song's cost record |

A decision counts every call since the last decision before it.

A call with an earlier time than the last decision is in what the record was started with. Every other call must be in the record itself, or it is named as missing.

## Words (unchanged)

| Where | Text |
|---|---|
| window's attempt list, 0 booked | `error response (HTTP N), no usage reported; assumed not billed` |
| window's attempt list, worst case | `usage not reported; worst case charged; ...` |
| next request over the limit | the existing sentence of that limit |

No new sentence for the person. If the implementation needs one, it is marked for the owner first.
