# Feature Specification: Verified stop at the tool-turn ceiling and a retained 429 (MG-1363, CAP-0077)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1363 "Privacy/provider: provider request (send preview, payload, egress), system: create". Acceptance (two items, no AC ids in the ledger): (1) at the tool-turn ceiling, check a final authorized text-only answer or a predeclared stop; independently verify per-role reservation bounds and no extra call; plant a hidden model retry. (2) clock a rate-header wait independently; after a sent request returns 429, retain the attempt, record the arm wait, observe zero replay and zero key rollover.

## What already exists on main

- The one final request without tools at the provider-call limit (MG-1101, `core.final_turn`), the predeclared stop after a tool (MG-1953) and the role's share precheck for multi-call plans (MG-678).
- The single budget retry loop: a 429 is the only failure resent automatically, by policy; a policy with no retry kinds resends nothing (MG-176/177).
- Rate limits never move a call to another key (key rollover reasons are cap, credit, all keys, combined cap and removal only).

This feature adds the independent checks the acceptance asks for and records the wait an arm takes after a 429. It does not change the defaults.

## Clarifications

### Session 2026-12-22

- Q: Where is the independent call count taken? → A: a counting loopback provider under the budget layer (test only); the verdict compares it with the loop's providerCalls and the ledger's sent attempts.
- Q: What is the "arm wait" when the arm does not resend? → A: the retry-after value of the 429, recorded on the attempt; the arm's next send on that provider is held until it has passed, measured on an injected clock.
- Q: What does "no automatic resend" mean in settings terms? → A: a retry policy with maxRetries 0 (an existing valid setting) plus a new hold option, off by default; the default policy and maxRetries 0 without the option are unchanged.
- Q: What does the reservation bound cover at the ceiling? → A: limit requests without the final turn, limit + 1 with it; a plan larger than the role's share is refused before sending.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The ceiling ends with one authorized answer and nothing more (Priority: P1)

An experiment arm or a studio role runs a tool loop with a provider-call limit. When the limit is reached, the run must end with either one final text-only answer (when the final turn is authorized) or the stop the caller declared beforehand. No extra provider call may happen: not from the loop, and not from a provider layer that quietly retries. The role's reserved budget must cover every call that was made.

**Why this priority**: an unseen extra call spends money and breaks the arm's comparability.

**Independent Test**: a scripted loopback provider that always asks for a tool; a call counter placed at the transport, outside the loop. With the final turn authorized: the loop makes exactly limit + 1 calls, ends with a text-only answer, and the role's reservation covers limit + 1 requests. With it off: exactly limit calls and the declared stop. A planted provider layer that retries once in secret is caught: the transport counter disagrees with the loop's own count.

**Acceptance Scenarios**:

1. **Given** the final turn is authorized, **When** the limit is reached, **Then** one final request without tools is sent and its text-only answer ends the run; total calls = limit + 1 by the independent counter.
2. **Given** the final turn is not authorized, **When** the limit is reached, **Then** the run ends with the declared stop and no further call; total calls = limit.
3. **Given** the final reply asks for a tool anyway, **When** it arrives, **Then** it is refused as an invalid final turn and no tool runs.
4. **Given** a plan whose calls exceed the role's share, **When** it is prechecked, **Then** it is refused before anything is sent.
5. **Given** a planted hidden retry, **When** the check runs, **Then** the independent count is higher than the loop's count and the verdict fails.

---

### User Story 2 - A 429 is kept, waited out and never replayed or moved to another key (Priority: P2)

An arm that runs with "no automatic resend" sends a request and gets 429 with a retry-after header. The attempt is kept in the ledger as sent, the wait the arm takes (the header's value, measured by an independent clock) is recorded on it, the request is not replayed, and the key in use does not change.

**Why this priority**: experiment cells must not be silently resent or moved to another key.

**Independent Test**: loopback provider returning 429 with retry-after 1500 ms; a fake clock; the arm's no-resend policy. Ledger: one sent attempt with failure http.429 and arm wait 1500 ms; the fake clock advanced by 1500 ms; the loopback saw one request; the key ring's active key and rollover log unchanged.

**Acceptance Scenarios**:

1. **Given** the no-resend arm policy, **When** 429 with retry-after arrives, **Then** one attempt is retained with its wait recorded, and the call returns the failure.
2. **Given** the default policy, **When** 429 arrives, **Then** behaviour is unchanged (resend within the policy's limits).
3. **Given** any policy, **When** 429 arrives on a key ring, **Then** no key rollover is recorded.
4. **Given** the planted hidden retry, **When** the check runs, **Then** the loopback sees two requests and the check fails.

### Edge Cases

- A 429 without retry-after: the arm wait is 0 and is recorded as "no header".
- A spend-limit refusal (not a 429): unchanged; it is never resent.
- Cancellation during the wait: nothing more is sent.
- A reply that does not report usage at the final turn: the reservation check uses the worst case.
- Stored ledgers without the new wait field read as before (no wait recorded).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A ceiling verdict MUST compare the loop's reported calls, an independent count of calls that reached the transport, the final-turn outcome and the role's reserved requests, and fail when they disagree or the final turn is not text-only or the declared stop.
- **FR-002**: The final turn MUST be sent only when the caller authorized it beforehand; otherwise the run ends with the declared stop.
- **FR-003**: Each attempt MUST record the wait the arm took after a 429, taken from the provider's retry-after value, as a separate field from the pacing wait.
- **FR-004**: An arm policy with no automatic resend (maxRetries 0) MUST send nothing more after a 429 and keep the attempt as sent. When the arm also sets the hold option (off by default), its next send on that provider MUST wait until the recorded wait has passed on the injected clock; without the option, maxRetries 0 behaves exactly as today.
- **FR-005**: A 429 MUST never cause a key rollover.
- **FR-006**: Defaults are unchanged; tests use loopback or scripted providers only, and their results never count as real-model results.

### Key Entities

- **Ceiling verdict**: loop calls, transport calls, reserved requests, final-turn outcome, pass or the reasons it fails.
- **Attempt record** (existing): gains the arm wait after a 429.

## Success Criteria *(mandatory)*

- **SC-001**: In 3 of 3 ceiling cases (authorized, not authorized, tool asked on the final turn) the transport count equals the expected count and the verdict is correct.
- **SC-002**: The planted hidden retry is caught in both stories.
- **SC-003**: After a 429 under the no-resend policy: 1 request seen, 1 attempt retained, wait recorded to the millisecond, 0 key rollovers.

## Assumptions

- "Rate-header wait" is the retry-after value of the 429 reply; proactive pacing from the rate-limit headers of successful replies is MG-1369 (same group). The no-resend arm policy is an existing setting (a retry policy with no kinds).
- No new send path: the change only counts, records and delays requests the caller already consented to; consent before the first call and the no-silent-fallback or switch rule are unchanged (a 429 never moves to another key or provider).
- About 2.5 hours. No metric registry rows; nothing the CHART reads. No GUI part.
