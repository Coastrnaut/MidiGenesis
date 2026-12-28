# Research: Cost limits count enough

All pages were read on 2026-12-27. The first eight are the official Claude API docs. The last two belong to one compatible service, as an example.

| Page | What it settles |
|---|---|
| https://platform.claude.com/docs/en/api/errors | meaning of each status and error type; errors inside a stream |
| https://platform.claude.com/docs/en/api/rate-limits | what a 429 and the two spend-limit answers are |
| https://platform.claude.com/docs/en/build-with-claude/batch-processing | failed requests of a batch aren't billed |
| https://platform.claude.com/docs/en/build-with-claude/thinking/pricing | returned thinking is billed as input, at full length |
| https://platform.claude.com/docs/en/build-with-claude/thinking/reference/context-and-caching | which models keep which earlier thinking; a worked count |
| https://platform.claude.com/docs/en/build-with-claude/token-counting | thinking of the turn in progress counts as input |
| https://platform.claude.com/docs/en/build-with-claude/refusals-and-fallback/pricing | a model's refusal reports usage and can be billed |
| https://platform.claude.com/docs/en/about-claude/pricing | no word on failed requests; tokens of the system text that comes with tools |
| https://console.groq.com/docs/errors | 422 can mean that the model wrote something wrong; 424 and 498 exist; it says that 5xx aren't charged there, and nothing about 4xx |
| https://console.groq.com/docs/structured-outputs | a 400 can come after the model has written JSON that doesn't fit the schema (when not strict) |

## R1 - Which errors cost nothing (O2)

- **What the docs say, and don't say**: neither the errors page nor the pricing page says whether a failed normal request is billed. So "not billed" is a conclusion from what
  the status means, not a quote. The one written promise is about batches: errored requests, internal server errors included, aren't billed.
- **Decision** (ruling 457), per error. "Claude" is Claude's own address, "compatible" is every other address:

  | Status, type | The page's meaning | Claude | Compatible |
  |---|---|---|---|
  | 400 `invalid_request_error` | format or content of the request; also a spend limit the person set | nothing | worst case; nothing only when recognised as a spend limit, or as "too long" by a code or words that name the context |
  | 401 `authentication_error` | the credential | nothing | nothing |
  | 402 `billing_error` | billing or payment information | nothing | nothing |
  | 403 `permission_error` | the key may not use the resource | nothing | nothing |
  | 404 `not_found_error` | resource not found | nothing | nothing |
  | 409 `conflict_error` | conflict with the state of a resource; doesn't say when it is noticed | worst case | worst case |
  | 413 `request_too_large` | more bytes than allowed | nothing | nothing |
  | 422 | not on Claude's page; on the example page "semantic errors" or something the model made up | worst case | worst case |
  | 429 `rate_limit_error` | rate limit, ramp limit or monthly spend cap reached | nothing | nothing |
  | 408, 499 | not on Claude's page; by their general meaning a timeout and a call the caller ended | worst case | worst case |
  | 424, 498 and other 4xx | Claude's page only says that `invalid_request_error` may be used for them, not that nothing ran | worst case | worst case |
  | 500 `api_error` | unexpected error inside the service | worst case: doesn't say how far it got | worst case |
  | 504, or `timeout_error` with any status | timed out while processing | worst case: work was done | worst case |
  | 529 `overloaded_error` | temporarily overloaded | worst case: doesn't say whether it ran | worst case |
  | 502, 503, 520 and unknown | not on Claude's page | worst case | worst case |
  | error event after a 200 | the answer had started | worst case, whatever its type | worst case |
  | batch result `errored` | Claude: not billed, in writing | nothing | as the rows above, by its status |

- **Rationale**: the rule of rulings 452, 454 and 455. A wrong "worst case" costs room in a limit; a wrong "nothing" lets a limit be passed.
- **Alternatives considered**: 529 as "nothing", because it usually means the request wasn't accepted (the page doesn't say so, and the same type also comes inside a started answer);
  keeping the worst case for 4xx too (ruled out by the order, and a rate limit would then use up the limit by itself); every status from 400 to 499 as "nothing" (our first version: it books an unknown one as free, and a compatible 400 or 422 can come after the model has worked);
  the example service's promise that its 5xx aren't charged (one service's word; the program can't tell which compatible service answers).
- **Silence of the pages**: that a refusal from 400 to 429 isn't billed is said on no page, for no service. It is a conclusion, for a compatible address by the general meaning of the status only.

## R2 - One rule for all limits

- **Decision**: `keyRingCostWithoutUsage` (`include/midigenesis/ai/key_ring.h`) is the shared rule. It is complete over all failure kinds and the key limit and the cost record use it already.
  The window limit (`BudgetedProvider::recordResult`) and the verb limit (`settleFor`) use it too. It gets a closed list of statuses: "nothing" for a refusal needs 401, 402, 403, 404, 413 or 429, or 400 from Claude's own address, or a 400 recognised as a spend limit or as too long for the context.
- **Why the status and not the kind alone**: the kind is taken from the error's type first. A `rate_limit_error` or `billing_error` with a status of 500 or above, a 409 and a 499 would be "nothing" today in the key limit.
- **"Exactly when"**: a place books 0 when the shared rule says so or when nothing had left (`failedBeforeSending`), and in no other case. So "too long" with status 400 or 413 becomes free in the verb limit; today only that limit keeps the worst case for it.
- **Finding, second place of O2**: `settleFor` decides by kind alone for `RateLimited` and `SpendLimit`, and takes `Authentication`, `Permission` and `NotFound` without a status as "not sent". The stream reader gives those kinds without a status when the error comes inside a started answer
  (`stream.cpp`, `kindForErrorType`). The journal then books 0, while the window, the key limit and the cost record keep the worst case.
- **Unchanged**: the song's record (`PersistentBudgetProvider::forward`) keeps the reservation after every request that left, refusals included.
- **Two exceptions, too high on purpose** (ruling 457): (1) a cancel right before sending is of the kind `Cancelled`, which the shared rule always keeps before it looks at anything else; so the key's reservation stays. The window, the verb limit and the cost record see "cancelled before request" and book 0. (2) `context.exceeds_configured`
  is of the kind "too long" without a status and isn't known as "not sent"; so all four places keep the worst case. Making (2) known as "not sent" would also change what the retry rules, the role tasks and the journal say about it.
- **Side effect that is wanted**: `KeyRolloverProvider` stores a carry-over only when a spend refusal is confirmed as not run. With a status that isn't in the closed list it no longer counts as confirmed.
- **Alternatives considered**: a second rule in the budget code (two rules drift apart, which is how O2 arose); moving the function to another header (renames in files another agent changes now).

## R3 - A compatible usage without counts (O3)

- **Decision**: "given" needs `prompt_tokens` as a whole number of 1 or more and `completion_tokens` of 0 or more. Otherwise `reported` is false, and all layers do what they do for a missing usage today.
- **Rationale**: the Claude reader (`claude.cpp`, `parseMessagesResponse`) has the same strict count. The input is stricter here because a compatible server has no separate cache counts: its prompt count holds everything, so 0 can't be true.
- **Broken values**: `QJsonValue::toInteger(-1)` returns the default for a text, a fraction, null, a missing key and a number out of range. No own parser is needed.
- **One good count** (ruling 457, in the manner of 455): the client keeps the good count beside `reported` = false. Each place that gets it books the larger of the worst case and "input: the larger of estimate and good count; output: the larger of limit and good count" at the price asked for.
  One function gives this number to all places. It asks nothing about the address: a whole Claude answer with one broken count is treated the same. The counts of a Claude answer that broke off stay unused, as today.
- **Hidden reasoning**: the breakdown is information only and part of the output count. A broken one is dropped (`reasoningReported` false).
- **Local server**: without a price its cost is unknown, not 0, before and after; nothing is added to the known cost. Its counts are kept apart from Claude's (one shared count per kind of provider).
- **Alternatives considered**: using `total_tokens` at the output price (the highest it could be) - it is a bound too, but one more rule for a case no known server shows.

## R4 - How long returned thinking is (O4)

- **Facts**: a thinking block that stays in the context is billed as input at the length of the full thinking, even when its text is empty. The docs' example: a first request with 64 input and 505 output tokens, 163 of them hidden thinking; the next request had 583
  input tokens. So an answer that goes back costs about its own output tokens as input.
- **What the program knows**: the block's bytes (text and signature) and the output tokens the answer reported. The signature is an encrypted copy of the thinking, but the docs give no ratio between its size and the tokens. So the bytes alone are no safe bound.
- **Decision**: the turn carries `answerTokens`, the output tokens of the answer it came from (the request's output limit when the usage wasn't given). The estimate of such a turn is the larger of `answerTokens` and the byte estimate with the thinking blocks included.
  `max_tokens` is a hard limit on thinking and text together, so the fallback is a bound.
- **Which turns**: every assistant turn with kept blocks. Older models drop earlier thinking and don't bill it; counting it there is too high, never too low. The tool loop sends every step of the turn in progress, and all models bill those.
- **Which bytes**: every kept block except `text` and `tool_use`, which the estimate counts from the turn already.
- **Alternatives considered**: only the bytes (no safe bound, see above); only `thinking_tokens` (leaves out progress updates, which the pricing page counts in the output but not there); always the output limit (far too high: 64,000 tokens for each step).

## R5 - Where the estimate is used

`preflightEstimate`, the window limit, `PersistentBudgetProvider::reservationFor`, `spendWorstCaseMicros`, the verb preview, the key ring's worst case and the studio's payload preview all call `estimateInputTokensUpperBound`. None has a copy. Only the tool loop sets the kept blocks, so only role tasks with tools change.
The context check of a compatible server calls it too; its answers never have kept blocks, so its numbers don't change.

## R6 - How the program knows that a failure is free

- **Decision**: a field `knownFree` on the failure. The Claude client sets it on a status 400, and the Claude batch route on an `errored` result, when the address that the request went to is `https://api.anthropic.com` (host compared as `classifyHttpRoute` in `live_call_guard.h` does: letter case and a last dot don't matter; no other host counts).
  Its default is "no", so a failure that nobody marked keeps the worst case for a 400. Cancelled and expired results of a batch are built by the same helper and don't get it.
- **"Too long" from another address**: the program recognises "too long" by words, and the bare words "too long" are enough for it. They can also mean that the work took too long or that the written answer was too long, which comes after the model has worked. So the mark needs the code `context_length_exceeded` or words that name the context ("context length", "context window", "maximum context"). The kind of the failure, and with it the words for the person, stays as it is.
- **Why not the code or the kind of provider**: both clients give `http.400` when the body has no error type. The provider kind "Claude" is also used when the person has entered another address for a server that speaks Claude's format.
- **Why on the failure**: the shared rule gets only the failure, and all layers pass it on as a whole, as they do with the status.
- **What a test can't reach**: the line that marks a normal request needs the real address. The function that decides it is tested with written addresses, and a stand-in on this computer proves that other addresses aren't marked. If the line were missing, a 400 would be booked too high, never too low. The outside reader checks the line.
- **Alternatives considered**: a mark only for the origin (our earlier version: it can't say that a "too long" named the context); reading the host out of the provider's name (a text for people); a second parameter for the rule (every caller could forget it).

## R7 - A batch that isn't taken (ruling 458)

- **Decision**: `submit` asks the shared rule. `Release` means refused; every other answer that isn't an acceptance is "unknown", which `BatchSender` already books at the worst case and never sends again.
- **Rationale**: a 409, a 422 or an unknown status doesn't say that no batch was made. Dropping the booking would then let the limit through, and the person could send the batch a second time.
- **Price**: after a 422 of a compatible service the person can't simply send the same batch again; the existing words say that it isn't known whether the provider took it. Too much, never too little.
- **Alternatives considered**: leaving 409 and 422 as refused, because the service checks a batch before it takes it (no page promises that nothing was made).

## R8 - The clock that goes back (FR-014)

- **Facts**: `missingCalls` skips a call whose time is before the last decision; `stillKnown` adds a call whose time is at or after it. Both times are the plain clock. Set back in between, the earlier call is counted in the opening amount and also asked for in the new record, so the record is called damaged and the next decision adds the call again.
- **Decision**: the decision is dated after every call that it counts, and a call at or after the last decision. Both happen under the studio-wide limit lock, so no call falls in between.
- **Why both halves**: with the first alone, the decision can lie ahead of the clock. A call made after it would get an earlier time and be left out when its line in the record is lost: too little.
- **What it shows**: a call can carry a time up to the step of the clock later than the clock shows. It is the order that counts there.
- **Alternatives considered**: the call's number in place of its time (the decisions file has no number, and old files would need a second rule); a monotonic clock (it doesn't survive a restart).

## Found, not part of this feature

- The stream reader gives no counts for an answer that broke off (`stream.cpp`, `result`), although the input count of its first event is exact. If it is above the estimate, the booking is below a cost that is already known. Older than this feature; named in the spec's assumptions.

- The service adds its own system prompt when tools are offered (285 to 804 tokens, by model; pricing page, "Tool use pricing") and another one while thinking is active. The estimate doesn't name them. Its 2 bytes per token usually cover them, but not for a very small request with tools. After O4 the part for returned thinking has no spare room either. It stands in the spec's assumptions and has the id MG-5241.
