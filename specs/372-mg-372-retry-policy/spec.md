# Feature Specification: MG-372 Retry policy

**Feature Branch**: `worktree-agent-a92e01ab83dc5c509` (spec directory `372-mg-372-retry-policy`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-372 Retry policy: Classify failures; explicit retry for ambiguous billable request,
bounded allowed retries with attempt IDs. Reuse MG-341 decisions (request journal pending decisions, explicit
acknowledged retry of unknown/incomplete billable requests) and MG-493 pause semantics (429, spend limit and 529
overload pause for the musician; never retried automatically). Acceptance: Mock timeout/429/5xx and persisted
accounting tests. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Commit protocol and recovery" items 1-2 (attempt ID and budget reservation
before every request; a crash or ambiguous outcome around dispatch is conservatively uncertain; "expose uncertain result
and retry choice") and section 6 ("request intent/attempt kept, conservative reservation for uncertain outcomes;
explicit retry authorization, no hidden duplicate charges"; "no account switching to evade usage limits"). Builds on the
MG-340 request intent journal, the MG-341 pending decisions, the MG-485 provider budget ledger, the MG-493 provider
failover policy (pauses) and the MG-177 failure kinds.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Does the chain bound stop a musician's explicit retry as well as automatic ones? → A: Two bounds. Automatic
  retries happen only while the chain has fewer than the automatic maximum (default 3 attempts); every retry, explicit
  ones included, is refused once the chain reaches the hard maximum (default 6 attempts, configurable up to 10), so a
  manual retry after "retries exhausted" is possible but still bounded.
- Q: How is a server error that did reach the provider accounted? → A: Conservatively, as before: the reported cost
  when usage is known, otherwise the attempt's reservation (the provider may bill). Only failures proven unsent count 0.
- Q: How is an explicit retry of a failed (exhausted or permanent) attempt made, given the MG-341 decisions cover only
  uncertain and incomplete attempts? → A: Through the retry policy's explicit retry, by a person only, for the latest
  attempt of a chain whose last failure is transient or permanent; it records a new linked intent with its own
  reservation. Uncertain and incomplete attempts keep using the MG-341 resolve path, wrapped by the same bound check.
- Q: How does wait-and-retry after an MG-493 pause join the chain? → A: The pause resolution reserves the new
  provider-ledger attempt (MG-493, unchanged); the retry policy then records the journal intent linked both to the
  paused attempt (retry of) and to that ledger attempt, so the charge is counted once.
- Q: Is HTTP 408 (request timeout answered by the server) transient or ambiguous? → A: Transient: the server states it
  did not process the request. A client-side timeout after sending stays ambiguous.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A clearly transient failure is retried a bounded number of times, each try visible (Priority: P1)

An AI role asks a provider for a musical result and the provider answers with a server error (for example 500, 502 or
503), or the host name of the provider could not be looked up so nothing was sent. MidiGenesis may try again on its own, but only
a small fixed number of times. Every try is a separate, numbered attempt with its own identifier, its own budget
reservation and its own record in the project, so the musician can see exactly how many requests were made and what
each one counted against the budget. When the bound is reached, or the budget would be exceeded, the work stops as
failed with a plain explanation and a manual retry choice.

**Why this priority**: Transient server faults are common; retrying them a little saves the musician work, but only
if no request is hidden and nothing exceeds the approved budget.

**Independent Test**: Against a scripted mock that answers 503 twice and then succeeds, run one task through the retry
policy: exactly three requests reach the mock, the project holds three attempts linked as a chain (attempt 1, 2, 3)
with distinct identifiers, each with its own reservation, and the reopened project reports the same totals.

**Acceptance Scenarios**:

1. **Given** a mock that answers 503, 503, then a valid result, **When** the task runs, **Then** three attempts exist,
   attempts 2 and 3 name their predecessor, and the last one is the one whose result is recorded.
2. **Given** a mock that always answers 500 and a bound of two automatic retries, **When** the task runs, **Then**
   exactly three requests are made, the task is failed, the last attempt is marked "retries exhausted", and a manual
   retry is offered to the musician.
3. **Given** a session budget that covers only two reservations, **When** a transient failure would need a third
   attempt, **Then** no third attempt is recorded or sent and the refusal names the budget.
4. **Given** a host name that could not be looked up (nothing sent), **When** it is retried, **Then** the failed attempt
   counts nothing against the budget.

---

### User Story 2 - A request with an unknown outcome is never repeated without my say (Priority: P1)

A request timed out after it was sent, or the connection broke while the answer was arriving. The provider may have
processed (and charged for) the request. MidiGenesis does not repeat it on its own. It records the attempt as
uncertain (or incomplete) and shows it with the MG-341 choices: retry or abandon. Retrying a billable uncertain request
requires the musician to acknowledge that this may be charged twice. The retry is a new numbered attempt linked to the
uncertain one; both stay counted.

**Why this priority**: Hidden duplicate charges are explicitly forbidden by the plan.

**Independent Test**: A mock that times out after the dispatch mark: exactly one request reaches it, the attempt is
uncertain, a pending decision offers retry/abandon, and a billable retry without acknowledgement is refused; with
acknowledgement it creates attempt 2 linked to attempt 1.

**Acceptance Scenarios**:

1. **Given** a timeout after sending, **When** the policy runs, **Then** one request was made, the attempt and its task
   are uncertain, and no further request is made.
2. **Given** that uncertain billable attempt, **When** the musician retries without acknowledging a possible double
   charge, **Then** it is refused; **When** they acknowledge, **Then** a new attempt numbered 2 is created.
3. **Given** a stream that ended without its completion marker, **When** the policy runs, **Then** the attempt is
   recorded as response-incomplete and treated like an uncertain one.
4. **Given** an uncertain request on a non-billable (local) provider, **When** the policy runs, **Then** it is still
   not retried automatically, but retrying it needs no double-charge acknowledgement.

---

### User Story 3 - Rate limits, spending limits and overload pause the work (Priority: P1)

The provider answers 429 (rate limited), a spending-limit error, or 529 (overloaded). MidiGenesis never retries these
on its own, never changes account and never switches provider. The work pauses with the MG-493 choices (wait and retry,
continue offline, switch provider with fresh consent, cancel). If the musician chooses wait and retry, the new request
is a new numbered attempt linked to the paused one and still counts against the bound and the budget.

**Why this priority**: Repeating these requests automatically is exactly how limits are evaded or charges multiplied.

**Independent Test**: Mocks answering 429, 529 and a spend-limit error: each sends exactly one request, the outcome is
"paused" with the reason, and no further attempt is recorded until a person resolves it.

**Acceptance Scenarios**:

1. **Given** a 429 (even with a short retry-after hint), **When** the policy runs, **Then** exactly one request was
   made and the result is a pause with reason rate limited; the hint is shown, not acted on.
2. **Given** a 529 or a spend-limit answer, **When** the policy runs, **Then** the same holds with reasons overloaded /
   spend limit.
3. **Given** a paused attempt, **When** the musician chooses wait and retry, **Then** a new attempt linked to it is
   recorded (attempt number + 1), subject to the bound and budget.

---

### User Story 4 - Permanent failures and cancellations stop (Priority: P2)

Authentication, permission, invalid requests, refusals, a full context window, a response that fails validation, a
local policy or budget refusal and a cancellation are never retried automatically. A cancelled task never retries at
all (MG-371).

**Independent Test**: For each such failure the policy returns "fail" (or "stop" for cancellation) and one request at
most reached the mock.

**Acceptance Scenarios**:

1. **Given** a 401, 400, malformed response or context-exhausted answer, **When** the policy runs, **Then** the task is
   failed, one request was made, and no automatic retry follows.
2. **Given** a cancellation, **When** the policy runs, **Then** no retry is offered or made.

---

### User Story 5 - The record survives restart and adds up (Priority: P1)

After any of the above, closing and reopening the project shows the same attempts, the same chain links and numbers,
the same pending decisions and pauses, and the same budget totals. Reopening never sends anything.

**Independent Test**: Run a mixed scenario (transient retries, an uncertain request, a pause), close and reopen the
store, and compare the attempt chain, outcomes and budget totals with those computed before closing.

### Edge Cases

- A retry-after hint from the provider is shown but never waited on and acted on automatically for paused failures.
- A provider marks a 5xx as "do not retry" (x-should-retry false): treated as a permanent failure.
- An unknown HTTP status is treated as permanent (fail closed), never as transient.
- A network failure whose code does not prove nothing was sent is treated as ambiguous, not transient.
- The hard maximum counts every attempt in a chain, including explicitly authorised retries, so a chain can never
  exceed it.
- A retry is never created for an attempt that was already retried (one successor per attempt).
- A failure reported for an attempt that is not dispatched is refused without changing anything.
- Saving is failing: no new attempt is started (MG-337 pause on persistence failure).
- A read-only (second-instance) project refuses every write.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One pure classification MUST map each provider failure, together with whether its request may have
  been sent, to exactly one class: transient, ambiguous, paused, permanent or cancelled.
- **FR-002**: Server errors 500, 502 and 503 (not 504, not 529), an HTTP 408 answer and failures proven to have
  happened before any request byte was sent (the host name could not be looked up) MUST be transient. A provider "do not retry" hint MUST make them
  permanent.
- **FR-003**: Timeouts and network failures after sending (including 504 gateway timeouts and "unreachable" errors
  that do not prove nothing was sent), and responses that ended early, MUST be ambiguous: never
  retried automatically; recorded uncertain (or response-incomplete) and offered to the musician through the MG-341
  pending decisions (billable retry requires the double-charge acknowledgement).
- **FR-004**: 429, spend limits (402, spend-cap answers) and 529 MUST be paused with the MG-493 reasons and choices;
  never retried automatically, never another account or provider.
- **FR-005**: Every other failure kind (authentication, permission, invalid request, not found, refusal, malformed
  response, context exhausted, unsupported, policy/consent/credential/budget refusals) and unknown statuses MUST be
  permanent; cancellation MUST stop without any retry.
- **FR-006**: An automatic retry MUST be permitted only for the transient class, only while the chain has fewer than
  the automatic maximum number of attempts (default 3 = one try plus two retries; configurable 1..hard maximum) and
  only when a new budget reservation succeeds. No retry of any kind MUST be recorded once the chain holds the hard
  maximum (default 6, configurable 1..10).
- **FR-007**: Every retry (automatic, explicitly authorised or after a pause) MUST be a new attempt with its own
  identifier, its own reservation, its own durable intent record linked to its predecessor, recorded before anything
  is sent; the attempt number MUST be derivable from the stored links (1 + number of predecessors).
- **FR-008**: The policy MUST record each failure durably before deciding (failed, uncertain or incomplete, with the
  diagnostic code only) and MUST NOT dispatch anything itself; the caller dispatches a granted retry through the
  MG-340 dispatch mark.
- **FR-009**: A failure proven unsent MUST be recorded as costing nothing; any other failure keeps the existing
  conservative accounting (reported cost, or the reservation when usage is unknown).
- **FR-010**: Explicit retries of ambiguous attempts and wait-and-retry after a pause MUST respect the same chain bound
  and budget, and a chain MUST never fork (one successor per attempt).
- **FR-011**: When the bound or budget stops an automatic retry, the task MUST end failed with the reason
  "retries exhausted" or "budget" and a person (never an agent or the system) MUST be able to start an explicit retry
  of the chain's latest failed attempt, subject to the hard maximum and the budget.
- **FR-014**: Wait-and-retry after an MG-493 pause MUST record a journal intent linked to the paused attempt and to the
  new provider-ledger attempt (no second reservation), subject to the hard maximum.
- **FR-012**: All attempts, links, outcomes, pending decisions and budget totals MUST be identical after reopening;
  reopening MUST NOT send or retry anything.
- **FR-013**: The decision record (class, action, attempt number, reason) MUST be stored as an event with codes and
  identifiers only: no prompt, response body, key or personal path.

### Non-functional Requirements

- **NFR-001**: Classification and decisions are deterministic and contain no waiting; the policy never sleeps.
- **NFR-002**: The policy belongs to the Qt-free core; no network, no Qt.
- **NFR-003**: Existing MG-177/MG-341/MG-493 behaviour and tests stay unchanged.

### Key Entities

- **Failure class**: transient, ambiguous, paused, permanent, cancelled.
- **Retry decision**: class, action (retry automatically, ask the musician, pause, fail, stop, exhausted), attempt
  number, maximum attempts, pause reason, retry-after hint (display only), explanation.
- **Attempt chain**: attempts linked through "retry of"; number = position in the chain.
- **Retry policy settings**: automatic maximum and hard maximum attempts per chain.

### Non-goals

- No waiting/backoff timer in the durable policy (the caller decides when to dispatch a granted retry; no sleep in
  core). No automatic resolution of pending decisions or pauses. No change to account failover on 401/403 (MG-493).
- No GUI work in this feature; the existing pending-decision and pause surfaces present the outcomes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 429, 529 and spend-limit answers, exactly 1 request is made per task run (0 automatic retries).
- **SC-002**: For a timeout after sending, exactly 1 request is made and 1 pending decision appears.
- **SC-003**: For persistent server errors, at most the configured maximum number of requests is made (3 by default).
- **SC-004**: 100% of attempts, links and budget totals match before and after reopening in the tested scenarios.
- **SC-005**: 0 retries without a new durable attempt record.

## Assumptions

- Default maximum 3 attempts per chain (one try plus two automatic retries), matching the MG-177 default of two
  retries; a reversible default.
- "Proven unsent" is decided from stable failure codes (offline, unreachable, name lookup failed, local refusals);
  everything else after a dispatch mark is conservatively treated as possibly sent.
- Ambiguous outcomes are never auto-retried, even when not billable (local endpoints may forward data elsewhere and
  may have side effects); non-billable retries simply need no double-charge acknowledgement.
- Waiting between automatic retries is the caller's concern (the existing MG-177 backoff computation may be used);
  the durable policy never waits.
