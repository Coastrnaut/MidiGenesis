# Feature Specification: MG-371 Cancellation semantics

**Feature Branch**: `371-mg-371-cancellation-semantics`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-371 Cancellation semantics: Propagate cancellation to providers and workers; retain completed work, flag in-flight uncertainty (reuse MG-341). Acceptance: cancel mid-stream and during wait; no automatic retries after cancel."

**Dependency**: MG-370 (pause and resume); MG-341 (in-flight uncertainty in the request journal); MG-175 (streaming accumulator).

## Clarifications

### Session 2026-12-01

Each answer is a reversible default resolved without input (Round 3 agent rule); none is an owner approval.

- Q: What mechanism carries the signal? → A: The C++20 stop source / stop token / stop callback trio (thread-safe): providers register a stop callback that calls their `cancel()`; workers poll the token between stream events and wait on a condition variable that the token interrupts.
- Q: What state does a cancelled mid-stream request get? → A: MG-341 `recordIncomplete(attempt, "stream.cancelled", usage)`: attempt failed with response state incomplete, so it is a pending decision (retry or abandon) explaining that a charge may have occurred. The MG-359 cancel then moves the task to cancelled; the journal entry keeps the uncertainty.
- Q: What about a dispatched request whose worker never reports back (for example the process stops)? → A: Listed as in flight in the cancellation record; MG-340/341 recovery later marks it uncertain; it stays a pending decision. Cancellation never resolves it.
- Q: How is "no automatic retry" enforced? → A: An admission check refuses any new request intent (including `retryOf` intents) for a session whose cancellation record exists or whose status is cancelled; explicit person retries through MG-341 are still possible but their task is cancelled, so the dispatcher has nothing to run.
- Q: Where is the cancellation record stored? → A: One `session.cancel_record` event (payload `mg.cancel/1`) with subject = session, written before the MG-359 cancel; the MG-359 `session.status` event records the status change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cancel stops everything now, including a response being streamed (Priority: P1)

The musician cancels a session while a provider is streaming a response. The cancellation reaches the provider (its request is aborted) and every worker of the session at once. The partial streamed text is never used as a result. The request is recorded as having an incomplete response, so the musician later sees that it may have been charged and can choose to retry or abandon it; nothing retries by itself.

**Why this priority**: acceptance: "cancel mid-stream".

**Independent Test**: A scripted streaming provider delivers events one by one; after two text deltas the session is cancelled. The provider's cancel is called once, the stream consumer stops before the next event, no result is produced, the request is recorded as response-incomplete (MG-341), and it is listed as a pending decision with the choices retry and abandon.

**Acceptance Scenarios**:

1. **Given** a stream in progress, **When** the session is cancelled, **Then** the provider is told to cancel and no further events are consumed.
2. **Given** a cancelled stream, **Then** no partial content is stored as a result and the request is flagged as incomplete with a possible charge.

---

### User Story 2 - Cancel wakes a worker that is waiting (Priority: P1)

A worker is waiting (for example a rate-limit back-off or a retry delay of many seconds). Cancelling wakes it immediately; it does not wait out the delay and it sends nothing afterwards.

**Why this priority**: acceptance: "cancel during wait".

**Independent Test**: A worker waits for 10 seconds; the session is cancelled after 50 ms; the wait ends in well under a second and reports cancellation; no request is recorded afterwards.

**Acceptance Scenarios**:

1. **Given** a worker waiting 10 s, **When** cancel arrives, **Then** the wait returns within 1 s reporting cancellation.
2. **Given** a cancelled session, **When** any worker asks to send a request, **Then** it is refused.

---

### User Story 3 - Completed work is kept; uncertainty is flagged; nothing retries by itself (Priority: P1)

Cancelling records which tasks were cancelled and which requests were in flight. Completed tasks, stored candidates, staged versions and decisions stay exactly as they were. A request that was dispatched and has no answer stays flagged as unknown (MG-341), with the explanation that it may already have been charged. Never-sent requests are abandoned when the person cancels. After cancel, no request is sent automatically for any task of the session, including retries.

**Why this priority**: "retain completed work, flag in-flight uncertainty; no automatic retries after cancel".

**Independent Test**: Cancel a session with succeeded, waiting, running (dispatched) and queued tasks and a never-sent request. Succeeded tasks keep identical histories; candidates remain listable; the dispatched request is listed as in-flight in the cancellation record and becomes a pending decision after recovery; the never-sent one is abandoned; admission refuses new requests; the request count never grows afterwards.

**Acceptance Scenarios**:

1. **Given** a cancelled session, **Then** every completed task, candidate and staged version is unchanged.
2. **Given** a dispatched request at cancel time, **Then** it is listed as in flight in the cancellation record and is never retried automatically.
3. **Given** a cancelled session, **When** retry admission is asked for any task, **Then** it is refused.

### Edge Cases

- Cancelling twice: the second call changes nothing and reports the existing cancellation.
- Cancel by the system (for example on a persistence failure): tasks are cancelled and providers stopped, but never-sent requests are left for the person's decision (only the person abandons).
- A late successful response after cancel: if a worker still records a validated receipt, the candidate is kept (completed work) but the cancelled task is not reopened and nothing is applied automatically.
- A provider cancel callback that is registered after the cancellation runs immediately.
- Cancellation of a paused or interrupted session is allowed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Cancelling a session MUST signal every registered provider and worker of the session immediately (provider cancel called once each; waiting workers woken).
- **FR-002**: A stream consumer MUST stop consuming at the next event after cancellation and MUST never return partial content as a result; the request MUST be recorded as response-incomplete (MG-341).
- **FR-003**: Waits in workers MUST end promptly (within 1 second in tests) on cancellation and report it.
- **FR-004**: Cancelling MUST move every non-final task to cancelled (MG-359) while leaving succeeded tasks, candidates, staged versions, checkpoints and decisions unchanged.
- **FR-005**: Requests dispatched before the cancellation MUST be recorded as in flight in a durable cancellation record and MUST remain unresolved MG-341 decisions (never resolved or retried automatically).
- **FR-006**: Never-sent requests MUST be abandoned when the person cancels; left for the person when the system cancels.
- **FR-007**: After cancellation, no request (including retries) MAY be admitted for the session.
- **FR-008**: The cancellation core MUST be thread-safe, have no Qt or network dependency, and its records MUST survive reopen.

### Key Entities

- **CancellationSignal**: one per session run; cancel once; observers: providers (cancel callback), workers (poll or wait).
- **CancellationRecord**: actor, reason, time, cancelled tasks, in-flight requests, abandoned requests, kept (succeeded) task count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the mid-stream test, 0 events are consumed after cancellation and the provider cancel is called exactly once.
- **SC-002**: In the wait test, the wait ends in under 1 second after cancellation of a 10-second wait.
- **SC-003**: 0 requests are recorded for the session after cancellation (retries included).
- **SC-004**: 100% of completed work is unchanged and 100% of in-flight requests are listed in the cancellation record and remain pending decisions.

## Assumptions

- Real network transports are out of scope; scripted providers and streams exercise the propagation.
- The MG-359 `cancel` already moves non-final tasks to cancelled; this feature adds signalling, the durable record, MG-341 reuse and admission refusal.
