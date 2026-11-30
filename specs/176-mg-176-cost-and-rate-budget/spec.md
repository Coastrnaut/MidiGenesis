# Feature Specification: MG-176 Cost and rate budget

**Feature Branch**: `main` (spec directory `176-mg-176-cost-and-rate-budget`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-176 Cost and rate budget: Track token usage, estimated cost from user-configured pricing, max calls/time and explicit approval over cap. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: 429 retry bounded, no hidden billable retry; unknown prices labeled. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. No real provider is contacted and no money is spent by this
feature; real usage is MG-181 (owner-blocked).

- Q: What happens when a limit would be crossed and no approver is configured? → A: Fail closed: the attempt is refused with `limit_exceeded` and nothing is sent (an approver must be supplied explicitly to allow over-cap work).
- Q: Which token kinds count against the input-token limit? → A: All billed input: `input + cache creation + cache read` tokens; the total-token limit is that input sum plus output tokens.
- Q: Does an attempt that was never sent (refused by policy, consent, budget or cancellation) count against the request limit? → A: No. Only attempts that were handed to the provider count as requests; every attempt, sent or not, is still listed in the ledger.
- Q: Who owns the rate-limit retry loop given that MG-177 adds broader resilience? → A: The budget layer owns the single retry loop so every retry is budget-checked and recorded; MG-177 extends that same loop's policy (more failure kinds, backoff) instead of adding a second loop.
- Q: Does an unknown price require approval when no cost limit is set? → A: No. Without a cost limit, unknown prices are only labeled; with a cost limit, an unknown price makes the attempt over-cap (reason "cost unknown") and it needs approval.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A session never exceeds my limits without asking (Priority: P1)

A user who has enabled a model provider sets limits for a working session: how many requests may be
made, how many input and output tokens may be used, how much money may be spent (estimated) and how
long the session may run. Before every request MidiGenesis checks the limits against the worst case
of that request (its maximum output tokens, an upper estimate of its input, and the price of both).
If the request could cross a limit, it is not sent unless the user explicitly approves this one
request; without an approval it is refused with a typed "limit exceeded" result and nothing is sent.

**Why this priority**: Runaway requests that spend money or hang the application are threat T12;
budgets enforced before sending are its planned mitigation and a constitution requirement.

**Independent Test**: With a local test server standing in for the provider, a limit of two
requests allows two requests; the third is refused before any connection unless an approval
callback says yes for that request.

**Acceptance Scenarios**:

1. **Given** a request limit of 2, **When** three requests are made without an approver, **Then** the third is refused as limit exceeded and the test server sees exactly 2 requests.
2. **Given** an output-token limit of 500 and a request whose maximum output is 1000 tokens, **When** it is sent, **Then** it is refused before sending (worst case 1000 > 500).
3. **Given** an approver that approves, **When** a request would cross a limit, **Then** the approver is shown the limit, the current usage and the worst-case amount, and only that one request proceeds; the next over-limit request asks again.
4. **Given** a session time limit that has elapsed, **When** a request is made, **Then** it is refused before sending.

---

### User Story 2 - I see what I used and what it probably cost (Priority: P1)

After each response the session ledger shows requests made (including every retry), input, output
and cache tokens as reported by the provider, and an estimated cost computed only from prices the
user entered. When no price is configured for the model the cost is shown as "unknown" with the
reason, never as zero. When a provider does not report usage, the request is charged at its worst
case and labeled as such.

**Why this priority**: The user must be able to see consumption to make the approval decisions of
US1 and to notice unexpected spend; the acceptance requires unknown prices to be labeled.

**Independent Test**: With a price of 3.00 per million input tokens and 15.00 per million output
tokens entered by the user, a response reporting 1000 input and 2000 output tokens yields an
estimate of 0.033; with no price entered the same usage yields "unknown (no price configured for
model ...)".

**Acceptance Scenarios**:

1. **Given** user prices for a model, **When** a response reports usage, **Then** the ledger's estimated cost equals the hand-computed value.
2. **Given** no price for the model, **When** a response reports usage, **Then** the estimate is labeled unknown and the session total says that part of the cost is unknown.
3. **Given** a provider that does not report usage, **When** a response arrives, **Then** the ledger records the worst case (input estimate + maximum output) flagged "usage not reported".

---

### User Story 3 - Rate limits are retried a bounded number of times, visibly (Priority: P1)

When the provider answers "rate limited" (HTTP 429) and says the request may be retried, MidiGenesis
waits the time the provider asked for (bounded) and retries at most a configured number of times
(default 2). Every retry is a full, budget-checked and recorded request: a retry is never hidden
from the ledger, never bypasses a limit, and never happens when the provider says not to retry or
when the response is a spend-limit refusal. Cancelling during the wait stops immediately.

**Why this priority**: Acceptance "429 retry bounded, no hidden billable retry".

**Independent Test**: A local test server that always answers 429 with `retry-after: 0` receives
exactly 1 + 2 requests and the ledger lists 3 attempts; a 429 marked as a spend limit receives
exactly 1 request.

**Acceptance Scenarios**:

1. **Given** a server that always answers 429 retryable, **When** one request is made with the default retry bound 2, **Then** exactly 3 requests reach the server, the ledger records 3 attempts and the result is a typed rate-limited failure.
2. **Given** a 429 followed by a success, **When** a request is made, **Then** 2 requests reach the server and the result is the success.
3. **Given** a request limit of 1, **When** the first attempt is rate limited, **Then** no retry is sent (the retry would cross the limit and nobody approved it).
4. **Given** a spend-limit 429, or `x-should-retry: false`, **When** a request is made, **Then** exactly 1 request is sent.
5. **Given** `retry-after` larger than the configured maximum wait, **When** a 429 arrives, **Then** no retry is sent and the failure says how long the provider asked to wait.
6. **Given** a rate-limit wait in progress, **When** the user cancels, **Then** the result is cancelled within 100 ms and no further request is sent.

---

### User Story 4 - A local requests-per-minute pace (Priority: P3)

The user can cap requests per minute so that a batch of work does not trigger provider rate limits.
When the pace would be exceeded, MidiGenesis waits (cancellable) as long as the wait fits in the
session time limit, otherwise refuses.

**Why this priority**: Comfort feature; the hard protection is US1/US3.

**Independent Test**: With a pace of 2 per minute and an injected clock, the third request in the
same minute waits until the window frees; with a session time limit shorter than the wait it is
refused.

**Acceptance Scenarios**:

1. **Given** a pace of 2/minute, **When** three requests arrive at t=0, **Then** the third is delayed until t=60 s (injected clock), not refused.

### Edge Cases

- Prices entered as negative or non-finite numbers are rejected; a price table may hold several models; matching is by exact model id (no built-in model ids or prices are shipped).
- A cost limit is configured but the model has no price: the cost cannot be bounded, so the request needs explicit approval (reason "cost unknown").
- The input token count is not known before sending: an upper estimate from the request text is used and labeled as an estimate (not a provider count).
- A provider reports usage larger than the worst-case estimate: the ledger records the reported numbers; the next preflight uses the real totals.
- Limits set to 0 mean "no limit" for that dimension; all limits unset means unlimited except the retry bound.
- A request that fails before reaching the provider (offline, policy refused, consent required, cancelled before sending) is recorded as an attempt that was not sent and costs nothing.
- Concurrency: one ledger per session; calls are sequential in the session (the existing provider queue model).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST let the user configure per-session limits for requests, input tokens, output tokens, total tokens, estimated cost and wall-clock duration; 0 means unlimited for that dimension.
- **FR-002**: Before every attempt (first try and every retry) the system MUST check each limit against the worst case of that attempt and MUST NOT send an attempt that could exceed a limit unless an approver explicitly approved that attempt; without approval the result is a typed `limit_exceeded` failure with a stable code per dimension and nothing is sent.
- **FR-002a**: Without an approver the system MUST fail closed; only attempts handed to the provider count as requests; the input-token limit counts input + cache creation + cache read tokens and the total-token limit adds output tokens; with a cost limit set, an unknown price makes the attempt over-cap ("cost unknown").
- **FR-003**: An approval request MUST state the dimension, the limit, the current usage and the worst-case amount of the attempt; an approval covers exactly one attempt.
- **FR-004**: The system MUST record every attempt in the session ledger (sent or not, retry index, reported or worst-case usage, estimated cost or unknown, failure code).
- **FR-005**: Estimated cost MUST be computed only from user-entered prices per million tokens (input, output, cache write, cache read) for an exact model id; no prices or model ids are shipped. Missing prices MUST be labeled unknown with a reason and never treated as zero.
- **FR-006**: Unreported usage MUST be charged at the attempt's worst case and labeled "usage not reported".
- **FR-007**: On a retryable rate-limited failure the system MUST retry at most the configured bound (default 2, maximum 5) and only when the provider did not forbid retrying, the failure is not a spend limit, the requested wait is within the configured maximum wait (default 60 s), and the retry passes FR-002.
- **FR-008**: Waits (rate-limit retry and local pace) MUST be cancellable; cancellation ends the call with a typed `cancelled` failure without sending anything further.
- **FR-009**: An optional requests-per-minute pace MUST delay (not refuse) requests while the wait fits the remaining session time, else refuse with `limit_exceeded`.
- **FR-010**: The budget layer MUST be Qt-free and network-free (composition core rules) and MUST wrap any provider (mock, local or Claude) without changing the provider.
- **FR-011**: The threat register entry T12 "Token, cost and rate budgets" MUST cite the passing tests and the threat check MUST stay clean.

### Key Entities

- **Model price**: model id, prices per million tokens for input, output, cache write and cache read, currency label, source "user".
- **Budget limits**: the per-session limits of FR-001, retry bound, maximum retry wait, requests-per-minute pace.
- **Usage ledger**: totals (requests sent, attempts, tokens by kind, known cost, count of attempts with unknown cost) and the list of attempts.
- **Attempt record**: sequence number, retry index, sent flag, usage, usage-reported flag, cost estimate (known/unknown + reason), failure code.
- **Over-cap approval request**: dimension, limit, used, worst case, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a request limit of N, a test server receives exactly N requests out of N+1 attempts when no approval is given (0 extra).
- **SC-002**: With an always-429 server and retry bound R, the server receives exactly R+1 requests and the ledger lists R+1 attempts (no hidden retry).
- **SC-003**: Spend-limit 429 and `x-should-retry: false` responses lead to exactly 1 request.
- **SC-004**: 100% of cost displays for models without a user price read "unknown" with a reason; none read 0.
- **SC-005**: Cost estimates match hand-computed values to within 1e-9.
- **SC-006**: Cancelling during a rate-limit wait returns within 100 ms.

## Assumptions

- Prices are entered by the user from their provider's own pricing page; MidiGenesis shows where to find them but ships no figures (prices change and differ by account).
- The input-token upper estimate is ceil(characters / 2) + 16 per turn: deliberately pessimistic (typical tokenizers average more characters per token); it is labeled an estimate. Exact counting would require a network call and is out of scope.
- The ledger lives in memory for the session; persistence of usage history is part of MG-180 (session audit).
- Provider-side spend limits and tiers remain the provider's responsibility; this feature is a local guard, not an accounting system.
- Non-goals: no automatic price download, no currency conversion, no billing reconciliation, no exact provider token counting, no GUI settings page in this feature (the service API and approval callback are the contract; the GUI provider settings are MG-172).
- Rate-limit facts (429 `rate_limit_error`, `retry-after` seconds, spend cap 429 without `retry-after` and `error.details.error_code` `enforced_spend_limit_reached`) were verified on the official documentation on 2026-11-30 (see research.md).
