# Feature Specification: Cost limits count enough

**Feature Branch**: `feat/mg-5240-limits-count-enough` (id MG-5240, spec folder `specs/5240-mg-5240-limits-count-enough`)

**Created**: 2026-12-27

**Status**: Draft

**Input**: MG-5240: "The studio's cost limits count too little in three places." Source: `C:/GIT/MidiGenesis-tmp/closeout/cost-places.md`,
O2, O3 and O4. Rulings 457 and 458 and the readers of the code added more places since; they are in FR-013 to FR-017. The rule of rulings 452, 454, 455, 457 and 462 holds here too: what isn't known is booked at the highest it could have cost, never lower.

## Background (facts at 5a4d2a6e62)

Words used below:

- **Worst case**: the highest estimate of the input plus the full output limit, at the price of the model asked for. It is reserved before a
  request is sent.
- **Window limit**: the limits of the running studio window (cost, tokens, number of requests).
- **Other places that book**: the song's cost record, the limit of the song's AI verbs, the limit of each API key, and the request's cost record.
- **The song's cost record** adds up what a song has cost. **The request's cost record** is a line about one single request. They are two things.
- **Claude's own address**: `https://api.anthropic.com`, the address the request went to. What an answer says about itself doesn't count.
- **Compatible address**: every other address, also one that speaks Claude's format or says that it is Claude.
- **Paid address**: Claude's own address, or a compatible address that isn't on this computer. **Local server**: a compatible address on this computer.

What is wrong today:

- **O2**: the service answers with an error and gives no usage. The window limit books 0 for every error, also when the service failed while it
  worked. The song's record and the limits of the verbs and the keys keep the worst case for such a failure. So the window limit lets more through than was set.
- **O2, second place** (found while writing this): an error can come inside an answer that had already started. When it calls itself a rate, billing,
  credential, permission or "not found" error, the limit of the song's AI verbs books 0. The limit of the key keeps the worst case.
- **O2, third place** (found by the outside reader): every place books 0 for every refusal from 400 to 499, whoever sent it. A compatible service can answer 400 or 422 after its
  model has already written something.
- **O2, fourth place** (ruling 458): when the service refuses to take a whole batch, every status from 400 to 499 except 408 counts as "not taken", whoever sent it. The booking of the batch is then dropped, also after a 409, a 422 or an unknown status.
- **O3**: a compatible server sends a usage without the token counts. Every limit books 0, as if the answer had been free.
- **O4**: in a role task with tools, the model's earlier thinking is sent back with each step and is billed as input. The estimate leaves it
  out, so the worst case can be lower than the real cost.

- **Clock** (found on the Mac): when the person starts a new cost record, the program tells the calls before that decision from the later ones by their times. If the computer's clock was set back in between, an earlier call looks
  like a later one: the new record is called damaged and the next decision counts that call twice.

What the services say is quoted with its pages in [research.md](research.md). For O4 it matters that returned thinking is billed at its full
length, also when its text is empty.

## Clarifications

### Session 2026-12-27 (documented decisions; reversible)

After the outside reader's report on 2c36b6851b (`C:/GIT/MidiGenesis-tmp/closeout/judge-5240-spec.md`) and the lead's ruling 457:

- Q: Which errors surely cost nothing? → A: Only those of a closed list. From Claude's own address: 400, 401, 402, 403, 404, 413 and 429. From a compatible address: 401, 402, 403, 404, 413 and 429, and a 400 that the program recognises as a spend limit, or as "too long" because its error code or its words name the context (the bare words "too long" aren't enough: the request may have taken too long). Everything else keeps the worst case, 409, 422 and every unknown status included (table in FR-002).
- Q: Why is a 400 from a compatible address different? → A: Such a service can check what its model has written and answer 400 when the check fails. The model has then already worked, and the pages don't say whether that is billed.
- Q: Does "too long" cost nothing in the limit of the verbs too? → A: Yes. All four places ask the same shared decision, so they can't differ.
- Q: Two bookings are too high today. Are they repaired here? → A: No. They are exceptions in FR-002 with their reasons. Too high is allowed.
- Q: Only one of the two counts is good? → A: The higher amount is booked, as in ruling 455: a good count that is above its part of the worst case takes the place of that part. The cost still counts as unknown.

Added on the lead's order before the code (rulings 457 and 458, and two points that came up since):

- Q: What follows when a whole batch isn't taken? → A: The same table (ruling 458). A status that costs nothing means "not taken": the booking is dropped and the person can send the batch again. Every other status means "it may have been taken": the worst case of the batch stays booked, as after a lost answer today.
- Q: A billing or rate error in the middle of a stream books 0 in the verb limit. Is that a case of its own? → A: No. It is the row "an error inside an answer that had started" of FR-002, and it is repaired with it.
- Q: Does the clock that goes back belong here? → A: Yes, as User Story 4. It is the same limit, and it can block sending. Both sides get a safe order: a decision is never dated before a call that it counts, and a call is never dated before the last decision. With only the first half, a call made after the decision could look like an earlier one and be left out: too little.

Decisions of the first session that still hold:

- Q: The service's pages don't say whether a failed normal request is billed. What follows? → A: Only the meaning of the status counts. "Refused" means never run; "failed", "timed out" and "overloaded" don't say how far the work got, so they keep the worst case.
- Q: An error says "rate limit" or "billing" but its status is 500 or above, or it has none because the answer had started? → A: The worst case stays. Too high is allowed, too low isn't.
- Q: Are failed requests of a batch different? → A: Yes, at Claude's own address. The service says in writing that it doesn't bill them, internal errors included. They stay at 0. No other address has made that promise, so there a failed request of a batch follows the table like any other.
- Q: Is a count of 0 input tokens a count? → A: No. Every request has input, so 0 can't be true and counts as not given. 0 output tokens can be true and count.
- Q: Only the total is given? → A: Then the usage counts as not given, because input and output have different prices.
- Q: How long is returned thinking when its text is hidden? → A: At most as long as the whole answer it came with. The service reported that answer's output tokens; when it didn't, the output limit of that request counts.
- Q: Does the song's cost record release a refused request too? → A: No, it stays as it is: it keeps the worst case after every request that left, refusals included. That is never too low, and changing it would lower a booked amount.
- Q: Does the worst case count tokens too? → A: Yes. The window's token limits book the estimated input and the full output limit, as after a lost answer today.
- Q: Does a local server cost something now? → A: No. It has no price unless the person enters one. Its token limits count an unclear answer as they count a lost answer today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed paid request counts in every limit (Priority: P1)

A person has set a cost limit and works with a paid model. The service fails in the middle of a request and doesn't say what it cost. The
studio keeps the highest possible cost booked in every limit. A request that was surely refused before it ran takes nothing from the limits of the window,
the verbs and the keys.

**Why this priority**: it is the one a studio user meets most often, on every day the service is overloaded.

**Independent Test**: let a stand-in service answer with each error of the table in FR-002 and compare what each limit has booked.

**Acceptance Scenarios**:

1. **Given** a cost limit that has room for one worst case but not for two, **When** the first request fails with status 529 and no usage,
   **Then** the window limit has booked the worst case and refuses the second request before it is sent.
2. **Given** the same limit, **When** the first request is refused with status 429 and no usage, **Then** the window limit has booked 0 and the
   second request is sent.
3. **Given** each error of the table, **When** it arrives without usage, **Then** the window limit, the verb limit, the key limit and the
   request's cost record agree on "nothing" or "worst case", apart from the two exceptions of FR-002.
4. **Given** an answer that has started, **When** it breaks off with an error that calls itself a rate, billing, credential, permission or "not found" error, **Then**
   all four places keep the worst case.
5. **Given** an error of any status whose body names tokens, **When** it arrives, **Then** all four places and the song's cost record book the higher of the worst case and these counts, in what they count: tokens, money or both (FR-016).
6. **Given** a failed request inside a batch at Claude's own address, **When** the batch is collected, **Then** it is booked as 0, as today.
7. **Given** a status 400 that says neither "spend limit" nor "too long", **When** it comes from Claude's own address, **Then** all four places book 0; **When** it comes
   from a compatible address, **Then** all four keep the worst case.
8. **Given** a song's AI verb, **When** the service refuses the request with status 400 or 413 as too long, **Then** the verb limit books 0 like the other three places.
9. **Given** a batch that is being submitted, **When** the service answers with status 409, 422 or an unknown one, or a compatible address answers with a plain 400, **Then** the worst case of the batch stays booked and the batch counts as one that may have been taken;
   **When** the status is one of those that cost nothing, **Then** the batch counts as not taken and nothing stays booked.

---

### User Story 2 - A usage without counts is not a free answer (Priority: P2)

A person uses a compatible server on another computer. The server sends a usage that lacks the token counts. The studio treats it as "no usage
given": the worst case stays booked and the cost is shown as unknown.

**Why this priority**: every such answer is free in all limits today; but it needs a server that leaves the counts out.

**Independent Test**: let a stand-in compatible server send each broken usage of FR-004 and read the limits.

**Acceptance Scenarios**:

1. **Given** a priced model on a paid address, **When** its answer has a usage without the input count, without the output count, or with a count that is
   negative, broken, a text or empty, **Then** the answer is kept, and the window limit and the song's record keep the worst case.
2. **Given** the same address, **When** both counts are given, **Then** the cost is booked from them, as today.
3. **Given** a local server without a price, **When** its usage lacks the counts, **Then** the answer is kept, no cost is added, and the next request
   goes out as it does today after an answer without any usage.
4. **Given** a worst case of 5,000 input and 1,000 output tokens, **When** an answer gives 8,000 input tokens and no output count, **Then** 8,000 input and 1,000 output tokens are booked;
   **When** it gives 3,000 input tokens and no output count, **Then** the worst case is booked.
5. **Given** both counts are good and the breakdown of hidden reasoning is broken, **When** the answer arrives, **Then** the cost is booked from the two counts and the breakdown counts as not given.
6. **Given** another address that speaks Claude's format, **When** its answer says 0 input and 0 output tokens, whole or streamed, **Then** the usage counts as not given and the worst case stays; **When** it says 0 new input tokens and 900 read from the cache, **Then** the usage counts as given.
7. **Given** a whole answer with a broken tool call and a usage, **When** the program refuses it, **Then** the higher of the worst case and its counts is booked.
8. **Given** a refusal with status 429 and a worst case of 5,000 input and 1,000 output tokens, **When** its body names 100 input and 7 output tokens, or only the 7 output tokens, **Then** the worst case stays, in tokens and in money; **When** it names 100 input and 3,000 output tokens, **Then** 5,000 and 3,000 are booked;
   **When** it names no token, **Then** nothing is booked.

---

### User Story 3 - The estimate holds the returned thinking (Priority: P3)

A person starts a role task with tools on a model that thinks. Each step sends the earlier thinking back. The studio reserves enough for it, so a
limit stops the task before a step could go over it.

**Why this priority**: the real cost is booked when the usage arrives; only the reserve, and the worst case when no usage comes, are too small.

**Independent Test**: let a stand-in model answer with hidden thinking and a tool call, and compare the reserve of the next step with the tokens
that the first answer reported.

**Acceptance Scenarios**:

1. **Given** a first answer with hidden thinking that reported 20,000 output tokens, **When** the next step is estimated, **Then** the estimate of its input is at
   least 20,000 tokens for that answer.
2. **Given** a cost limit that has room for the next step without the returned thinking but not with it, **When** the task goes on, **Then** the step is refused before
   it is sent, and the notes made so far are kept, as at any other limit.
3. **Given** a request without returned thinking, **When** it is estimated, **Then** the number is the same as before this feature.
4. **Given** a request with returned thinking, **When** it is previewed, reserved and booked without usage, **Then** every place shows or uses the same number of input tokens.

### User Story 4 - A clock that was set back doesn't upset the cost record (Priority: P3)

A person's computer sets its clock back, for example after a wrong time zone or from the network. A cost record was damaged, and the person starts a new one. The new record is
accepted, and each earlier call counts once.

**Why this priority**: it is rare and never lets a limit be passed. But the person can be blocked until they decide a second time, and the calls then count twice.

**Independent Test**: record a call, set the test clock back, start a new cost record and send again.

**Acceptance Scenarios**:

1. **Given** a recorded call and a clock that is then set back by an hour, **When** the person starts a new cost record, **Then** the record is accepted, the next request can go out, and the earlier call counts once.
2. **Given** the same, **When** a request goes out after the decision and its line in the cost record is lost, **Then** this call is named as missing and isn't left out of the amount.

### Edge Cases

- A batch is refused because the program itself stopped it before sending: not taken, nothing booked, as today.
- The error comes from this program before anything left the computer: 0, as today, with the two exceptions of FR-002.
- The connection breaks, the person cancels after sending, the answer can't be read, or it is cut off: the worst case stays, as today.
- A compatible service refuses after its model has worked, for example because the written JSON doesn't fit the schema (400 or 422): the worst case stays.
- A compatible address answers 400 with "the request took too long" or "the generated answer is too long": the worst case stays, because nothing names the context.
- An error calls itself "too long" or "spend limit" but its status isn't one that costs nothing, for example 422 or 500: the worst case stays.
- A request of a batch that was cancelled or ran out of time keeps the worst case, as today, although the service doesn't bill it. Only its failed requests are 0. This holds at Claude's own address too.
- An answer that had started breaks off with a rate or billing error: the verb limit keeps the worst case, and the person still reads the words for a rate or billing error.
- The service reports a status that no list knows, for example 424, 498 or 520: the worst case stays.
- A failed request on a model without a price that the person allowed: its cost is unknown. With a cost limit set, the next request is refused with
  today's words for an earlier unknown cost, as after a lost answer.
- Only the output count is good and it is above the output limit, because the server didn't keep the limit: this count is booked with the estimated input.
- The answer of the first step reported no usage: the output limit of that step stands for the length of its thinking.
- The task goes on after a restart: the thinking isn't stored and isn't sent back, so it isn't counted.
- The person's program sends a chain of steps: the thinking of every earlier step that is sent back counts, not only the last one.
- The clock says a time with more than 15 digits in a damaged line: it isn't used for the date of a decision; its call is named as missing, as today.
- The answer names another model: rulings 452 to 455 hold unchanged. This feature only decides what happens without a usable usage.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a request that left the computer ends without usage figures, four places MUST use one shared decision between "costs nothing" and "the worst case stays":
  the window limit, the verb limit, the key limit and the request's cost record (the line about this one request; not the song's cost record, which stays as it is). Each of the four
  MUST book 0 exactly when the shared decision says "nothing", not only sometimes. Only the two exceptions of FR-002 differ.
- **FR-002**: That decision MUST follow this table. The first two rows are a closed list. An ending that isn't in the table MUST keep the worst case, and so MUST one that fits both a
  "nothing" row and a "worst case" row (the batch row alone goes before the others):

  | Ending without usage | Decision |
  |---|---|
  | Claude's own address refuses with status 400, 401, 402, 403, 404, 413 or 429, spend limits and "too long" included | nothing |
  | A compatible address refuses with status 401, 402, 403, 404, 413 or 429, or with a 400 that the program recognises as a spend limit, or as "too long" for the context: its error code is `context_length_exceeded`, or its words name the context length or the context window | nothing |
  | Any other status from 400 to 499 from any address: 408, 409, 422, 424, 498, 499 and every unknown one, and any other 400 from a compatible address | worst case |
  | An error of the kind "timed out" or "overloaded", with any status | worst case |
  | 500, 502, 503, 504, 529 and every other status of 500 or above, whatever the error calls itself | worst case |
  | An error inside an answer that had started, whatever it calls itself | worst case |
  | Connection lost, cancelled after sending, answer unreadable or cut off | worst case |
  | A failed request of a batch at Claude's own address, with the service's final word on it | nothing |
  | Stopped by this program before sending | nothing, with the two exceptions below |

  Two exceptions stay as they are today, on purpose (ruling 457). Both book too much, never too little, so no limit lets more through than was set:

  1. **A cancel right before sending, at the key limit**: the worst case stays reserved on the key. The other three places book 0. Reason: the key limit treats every cancel as unclear, since a cancel usually comes after sending.
  2. **The length check of a compatible address** (the request doesn't fit the configured context length and isn't sent): all four places book the worst case. Reason: the refusal looks like the service's own "too long", but has no status that proves it.

- **FR-003**: Where an answer gave its usage, it MUST be booked as before this feature, also when the answer counts as a failure (the model declined, for example). An answer that the program refuses follows FR-015. The counts in an error follow FR-016. The verb limit, which booked 0 after a spend refusal that named its usage, follows it too.
- **FR-004**: An answer of a compatible address, one that speaks Claude's format included, MUST count as "usage given" only when the input count is a whole number of 1 or more (in Claude's format: new input, cache written and cache read together) and the
  output count is a whole number of 0 or more. Otherwise the usage MUST count as not given in every limit and record, and the answer itself MUST be kept.
  When only one of the counts is good, every limit and record that gets it MUST book the higher amount: input tokens are the larger of the estimate and the good input count, output tokens the larger of
  the output limit and the good output count, at the price asked for. The cost MUST still be shown as unknown.
- **FR-005**: The optional breakdown of hidden reasoning MUST NOT decide whether the usage is given; a breakdown that isn't a whole number of 0 or more
  MUST count as not given.
- **FR-006**: A local server without a price MUST NOT add a known cost to any limit, whatever its answer says or lacks.
- **FR-007**: The estimate of a request's input MUST count, for each earlier answer sent back with thinking, at least the larger of (a) the size
  estimate of all that is sent back, thinking blocks included, and (b) the output tokens that answer reported, or the output limit of its request when it reported none.
- **FR-008**: The estimate of a request without returned thinking MUST stay the same number as before.
- **FR-009**: Every place that reserves, previews or limits a cost MUST use the estimate of FR-007; no place may keep an estimate of its own without it.
- **FR-010**: The length kept for FR-007 MUST NOT be sent, stored, shown or logged, and the thinking itself MUST stay as private as it is today.
- **FR-011**: This feature MUST NOT send anything more, repeat a request or switch a provider or key where that didn't happen before. Which
  requests are repeated stays unchanged.
- **FR-012**: The words the person reads MUST stay those of today: the existing words for "not billed", "usage not reported" and a reached limit cover
  every new case. A new sentence would need the owner's yes. No text of the program or its guides may say that a limit is exact: what isn't reported is booked at an estimate.
- **FR-013** (ruling 458): The submission of a whole batch MUST count as refused, with nothing booked, only when nothing had left the computer or when the shared decision of FR-001 says "nothing" for the answer. After every other answer that isn't an acceptance the
  worst case of the batch MUST stay booked, and the batch MUST count as one that may have been taken. The program MUST NOT submit it again by itself.
- **FR-014**: The decision to start a new cost record MUST be dated later than every call that it counts, and a call MUST NOT be dated before the last decision about its record, also when the computer's clock was set back.
  A decision MUST NOT leave out a call that was made after the decision before it.
- **FR-015**: A whole answer that the program refuses (a tool call that is broken or has no name, or an answer without its content) MUST keep the token counts that came with it. Every limit and record MUST book the higher of the worst case and these counts at the price asked for, by the
  rule of FR-004. The cost counts as unknown.
- **FR-016** (ruling 462): A usage in the body of an error (status 400 or above, and a failed request of a batch) MUST never lower what is booked. When it names at least one token, whole or not, every limit and record MUST book the higher of the worst case and its counts, in what it counts (tokens, money or both),
  also after an error that FR-002 calls "nothing". When it names no token, FR-002 decides.
- **FR-017** (ruling 462): When the price of the model that answered isn't known, or the answer doesn't name its model, and its usage costs more at the price asked for than the worst case, the request's cost record MUST book the same higher amount as the window limit.

### Key Entities

- **Cost decision**: for an ending without usage: "nothing" or "the worst case stays". One for all limits.
- **Known to be free**: a mark on an error: the service is known not to bill it. Unknown counts as "no".
- **Usage**: input and output tokens as reported; either given or not given, never "given as 0" when a count is missing. A single good count is kept as a lower bound.
- **Returned answer**: an earlier answer that goes back with the next step: its text, its tool calls, its thinking blocks, and the number of output
  tokens it was billed with (new, in memory only).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every row of the table in FR-002, for both kinds of address, one test compares what the window limit, the verb limit, the key limit and the request's cost record book with the table: 0 differences.
  The two exceptions are in the test as they are written.
- **SC-002**: With a limit that has room for one worst case, 0 further requests leave after one failure that keeps the worst case, and 1 leaves after a refusal that costs nothing.
- **SC-003**: For each broken usage of FR-004 on a paid address, the booked cost is the worst case, or the higher amount when one good count is above its part, and the answer's text is kept: 0 answers are booked as free.
- **SC-004**: For answers with hidden thinking that reported 100, 20,000 and 60,000 output tokens, the estimate of the next step is at least the sum of these output tokens and
  the tokens of the new text. This sum is the service's published rule for the input it bills; the check computes it itself.
- **SC-005**: For requests without returned thinking the estimates before and after are equal: 0 differences.
- **SC-006**: The tests of SC-001 to SC-004, SC-008, SC-011 to SC-014 fail on the code before this feature.
- **SC-007**: In a role task with returned thinking, the new number appears in 0 requests, request fingerprints, logs and stored files, and the number of requests sent
  in the tests of retries, keys and accounts is the same as before.
- **SC-008** (FR-005): For a breakdown of hidden reasoning that is negative, a fraction, a text or null, next to two good counts, 4 of 4 answers are booked from the two counts and 4 of 4 breakdowns count as not given.
- **SC-009** (FR-009): For one request with returned thinking, the input tokens in the cost preview, the window's reserve, the song's reserve, the key's reserve and the request's cost record are equal: 0 differences. (An AI verb of a song is always one single question, so it never sends thinking back.)
- **SC-010** (FR-012): In the tests of a 529, a 429, an unclear 400, a verb that is too long and a broken usage, every sentence shown to the person is one that the program had before: 0 new sentences.

- **SC-011** (FR-013): For each status of SC-001 and both kinds of address, a refused submission of a batch has the outcome of the table: 0 differences.
- **SC-012** (FR-014): With the clock set back by an hour between a call and the decision, the new record is accepted in 1 of 1 cases and the call counts once; a call that is made after the decision and lost from the record is named in 1 of 1 cases.
- **SC-013** (FR-004, FR-015, FR-016): For an input count of 0 in both of Claude's formats (whole and streamed), for 4 kinds of refused answer and for errors with a whole, a partial and an empty usage, the booked tokens and the booked amount are the ones worked out in the test: 0 differences.
- **SC-014** (FR-017): For an answer without a name and one of a model without a price, each with a usage below and above the worst case, the window limit and the request's cost record book the same amount: 0 differences.

## Assumptions

- The service's pages are the source for Claude's own address. For a compatible address the general meaning of a status is trusted only for 401, 402, 403, 404, 413 and 429: they speak of the credential, the money, the permission, the address, the size and the rate, not of
  something a model wrote.
- Booking too much is accepted: a person can start a new window or raise the limit. The songs and answers aren't affected.
- The conversion of 2 bytes to 1 token in the estimate stays. It is the program's existing upper bound for text.
- **Known gap, not closed here**: when tools are offered, the service adds a system text of its own (285 to 804 tokens by its pricing page) and bills it as input. The estimate doesn't name it. Its spare room for ordinary text usually covers it, but for a very small
  request with tools, and for returned thinking counted by its exact tokens, it may not. It has an id of its own, MG-5241.
- **Known gap, not closed here**: some ends of Claude Code after its start count as "never left" (MG-5246), and the output budget of a role adds nothing after a failed request (MG-5247). No money limit is wrong through them today.
- **Known gap, not closed here** (MG-5249): two token budgets outside the limits of this feature. The shared budget of parallel jobs books its reservation when no usage was given, also when a count that could be read is above it. With a key file that holds two accounts, the tokens named in a first 401 or 403 aren't counted
  when the second account then answers; Claude's own errors name none.
- **Known gap, not closed here**: a Claude answer that broke off has often already given its exact input count. The program throws the counts of an unfinished answer away and keeps the worst case. If that count was above the estimate, the booking stays below a cost that the service has already named.
  This is older than this feature.
- The program sends back only thinking, text and tool calls, which are all output of the earlier answer. If it ever sends back results of tools that run at the service, the larger of (a) and (b) in FR-007 is no longer enough.
- The paid test client is out of scope (MG-5239), as are O1, O5, O6 and O7.
- The base is the branch of gate 10; its owner changes files next to these. The code starts only when that branch is fixed.
