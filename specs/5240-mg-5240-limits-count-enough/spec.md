# Feature Specification: Cost limits count enough

**Feature Branch**: `feat/mg-5240-limits-count-enough` (id MG-5240, spec folder `specs/5240-mg-5240-limits-count-enough`)

**Created**: 2026-12-27

**Status**: Draft

**Input**: MG-5240: "The studio's cost limits count too little in three places." Source: `C:/GIT/MidiGenesis-tmp/closeout/cost-places.md`,
O2, O3 and O4. The rule of rulings 452, 454 and 455 holds here too: what isn't known is booked at the highest it could have cost, never lower.

## Background (facts at 5a4d2a6e62)

Words used below:

- **Worst case**: the highest estimate of the input plus the full output limit, at the price of the model asked for. It is reserved before a
  request is sent.
- **Window limit**: the limits of the running studio window (cost, tokens, number of requests).
- **Other limits**: the song's cost record, the limit of the song's AI verbs, the limit of each API key, and the cost record of each request.
- **Paid address**: the Claude service, or a compatible server that isn't on this computer. **Local server**: a compatible server on this computer.

What is wrong today:

- **O2**: the service answers with an error and gives no usage. The window limit books 0 for every error, also when the service failed while it
  worked. The song's record and the limits of the verbs and the keys keep the worst case for such a failure. So the window limit lets more through than was set.
- **O2, second place** (found while writing this): an error that comes inside an answer that had already started, and that calls itself a rate
  or billing error, is booked as 0 by the limit of the song's AI verbs. The limit of the key keeps the worst case.
- **O3**: a compatible server sends a usage without the token counts. Every limit books 0, as if the answer had been free.
- **O4**: in a role task with tools, the model's earlier thinking is sent back with each step and is billed as input. The estimate leaves it
  out, so the worst case can be lower than the real cost.

What the service says about the bill is quoted with its pages in [research.md](research.md). For O4 it matters that returned thinking is billed at its full
length, also when its text is empty.

## Clarifications

### Session 2026-12-27 (documented defaults; reversible)

- Q: Which errors surely cost nothing? → A: Those with which the service refuses the request before it runs: the statuses 400 to 499, except 408 and 499. Everything else keeps the worst case (table in FR-002).
- Q: The service's pages don't say whether a failed normal request is billed. What follows? → A: Only the meaning of the status counts. "Refused" means never run; "failed", "timed out" and "overloaded" don't say how far the work got, so they keep the worst case.
- Q: An error says "rate limit" or "billing" but its status is 500 or above, or it has none because the answer had started? → A: The worst case stays. Too high is allowed, too low isn't.
- Q: Are failed requests of a batch different? → A: Yes. The service says in writing that it doesn't bill them, internal errors included. They stay at 0.
- Q: Is a count of 0 input tokens a count? → A: No. Every request has input, so 0 can't be true and counts as not given. 0 output tokens can be true and count.
- Q: Only the total is given? → A: Then the usage counts as not given, because input and output have different prices.
- Q: How long is returned thinking when its text is hidden? → A: At most as long as the whole answer it came with. The service reported that answer's output tokens; when it didn't, the output limit of that request counts.
- Q: Does the song's cost record release a refused request too? → A: No, it stays as it is: it keeps the worst case after every request that left, refusals included. That is never too low, and changing it would lower a booked amount.
- Q: Does the worst case count tokens too? → A: Yes. The window's token limits book the estimated input and the full output limit, as after a lost answer today.
- Q: Does a local server cost something now? → A: No. It has no price unless the person enters one. Its token limits count an unclear answer as they count a lost answer today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed paid request counts in every limit (Priority: P1)

A person has set a cost limit and works with a paid model. The service fails in the middle of a request and doesn't say what it cost. The
studio keeps the highest possible cost booked in every limit. A request that was refused before it ran takes nothing from the limits of the window,
the verbs and the keys.

**Why this priority**: it is the one a studio user meets most often, on every day the service is overloaded.

**Independent Test**: let a stand-in service answer with each error of the table in FR-002 and compare what each limit has booked.

**Acceptance Scenarios**:

1. **Given** a cost limit that has room for one worst case but not for two, **When** the first request fails with status 529 and no usage,
   **Then** the window limit has booked the worst case and refuses the second request before it is sent.
2. **Given** the same limit, **When** the first request is refused with status 429 and no usage, **Then** the window limit has booked 0 and the
   second request is sent.
3. **Given** each error of the table, **When** it arrives without usage, **Then** the window limit, the verb limit, the key limit and the
   request's cost record agree on "nothing" or "worst case".
4. **Given** an answer that has started, **When** it breaks off with an error that calls itself a rate or billing error, **Then** the verb limit
   keeps the worst case.
5. **Given** an error of any status that does report its usage, **When** it arrives, **Then** the reported usage is booked, as today.
6. **Given** a failed request inside a batch, **When** the batch is collected, **Then** it is booked as 0, as today.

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

### Edge Cases

- The error comes from this program before anything left the computer: 0, as today.
- The connection breaks, the person cancels after sending, the answer can't be read, or it is cut off: the worst case stays, as today.
- A request of a batch that was cancelled or ran out of time keeps the worst case, as today, although the service doesn't bill it. Only its failed requests are 0.
- An answer that had started breaks off with a rate or billing error: the verb limit keeps the worst case, and the person still reads the words for a rate or billing error.
- The service reports a status that no list knows, for example 520: the worst case stays.
- A failed request on a model without a price that the person allowed: its cost is unknown. With a cost limit set, the next request is refused with
  today's words for an earlier unknown cost, as after a lost answer.
- The answer of the first step reported no usage: the output limit of that step stands for the length of its thinking.
- The task goes on after a restart: the thinking isn't stored and isn't sent back, so it isn't counted.
- The person's program sends a chain of steps: the thinking of every earlier step that is sent back counts, not only the last one.
- The answer names another model: rulings 452 to 455 hold unchanged. This feature only decides what happens without a usable usage.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a request that left the computer ends without usage figures, the window limit, the verb limit, the key limit and the request's
  cost record MUST use one shared decision between "costs nothing" and "the worst case stays".
- **FR-002**: That decision MUST follow this table. An ending that isn't in it MUST keep the worst case, and so MUST one that fits both a "nothing" row and a "worst case" row
  (the batch row alone goes before the others):

  | Ending without usage | Decision |
  |---|---|
  | Refused by the service with status 400, 401, 402, 403, 404, 409, 413, 422 or 429, spend limits and "too long" included | nothing |
  | Any other status from 400 to 499, except 408 and 499 | nothing |
  | 408 and 499, or an error of the kind "timed out" or "overloaded" with any status | worst case |
  | 500, 502, 503, 504, 529 and every other status of 500 or above, whatever the error calls itself, outside a batch | worst case |
  | An error inside an answer that had started | worst case |
  | Connection lost, cancelled after sending, answer unreadable or cut off | worst case |
  | A failed request of a batch, with the service's final word on it | nothing |
  | Stopped by this program before sending | nothing |

- **FR-003**: Where usage figures were reported, they MUST be booked as before this feature, whatever the ending.
- **FR-004**: An answer of a compatible address MUST count as "usage given" only when the input count is a whole number of 1 or more and the
  output count is a whole number of 0 or more. Otherwise the usage MUST count as not given in every limit and record, and the answer itself MUST be kept.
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
  every new case. A new sentence would need the owner's yes.

### Key Entities

- **Cost decision**: for an ending without usage: "nothing" or "the worst case stays". One for all limits.
- **Usage**: input and output tokens as reported; either given or not given, never "given as 0" when a count is missing.
- **Returned answer**: an earlier answer that goes back with the next step: its text, its tool calls, its thinking blocks, and the number of output
  tokens it was billed with (new, in memory only).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every row of the table in FR-002 that applies to it, each of the four places in FR-001 books what the table says: 0 differences.
- **SC-002**: With a limit that has room for one worst case, 0 further requests leave after one failure that keeps the worst case, and 1 leaves after a refusal.
- **SC-003**: For each broken usage of FR-004 on a paid address, the booked cost is the worst case and the answer's text is kept: 0 answers are booked as free.
- **SC-004**: For answers with hidden thinking that reported 100, 20,000 and 60,000 output tokens, the estimate of the next step is at least the sum of these output tokens and
  the tokens of the new text. This sum is the service's published rule for the input it bills; the check computes it itself.
- **SC-005**: For requests without returned thinking the estimates before and after are equal: 0 differences.
- **SC-006**: The tests of SC-001 to SC-004 fail on the code before this feature.
- **SC-007**: In a role task with returned thinking, the new number appears in 0 requests, request fingerprints, logs and stored files, and the number of requests sent
  in the tests of retries, keys and accounts is the same as before.

## Assumptions

- The service's pages are the source for Claude. A compatible paid address follows the general meaning of the HTTP statuses.
- Booking too much is accepted: a person can start a new window or raise the limit. The songs and answers aren't affected.
- The conversion of 2 bytes to 1 token in the estimate stays. It is the program's existing upper bound for text.
- The paid test client is out of scope (MG-5239), as are O1, O5, O6 and O7.
- The base is the branch of gate 10; its owner changes files next to these. The code starts only when that branch is fixed.
