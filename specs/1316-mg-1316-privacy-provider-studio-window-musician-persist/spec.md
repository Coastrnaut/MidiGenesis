# Feature Specification: Retry only the rate-limited plan request, on the musician's choice (MG-1316)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1316-mg-1316-privacy-provider-studio-window-musician-persist`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1316 (ledger source CAP-0030 row 1, unit RR04-0003; actor musician; artifact studio window; persist;
nearest MG-587, MG-471; scheduling group R7-G025), started under owner decisions 311 and 323. AC-1: "retry rate limited
stage only request: no send until retry; then exactly one request; brief and plan unchanged. Test
backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques [fail: planted: studio-screen where the retry rate limited
stage only request step is skipped, so "no send until retry; then exactly one request; brief and plan unchanged" does
not hold]".

**Reading**: the smallest testable reading. The studio's AI song flow has five steps (Brief, AI plan, Plan review,
Generate, Approve). The AI plan step sends one plan request and, when the provider answers "rate limited", stops and
announces it; nothing is resent automatically (provider-level automatic retries are off in the studio). Today the only
way forward is "Ask for a new plan", which saves the brief again as a new record and starts a fresh request from
whatever the Brief tab now holds. This feature adds "Retry this step": after a rate-limited plan request, the musician can
repeat exactly that request, once per press, without saving the brief again and without changing any stored plan.

Scope: the AI plan step only. The Generate step runs AI roles that fall back to the offline engine role by role on a
provider failure; retrying a rate-limited role is a separate feature (split, see Assumptions).

Terms:

- **Rate limited**: the plan request ended as a provider failure of kind `rate_limited` (HTTP 429 or the provider's own
  rate-limit answer), as stored with the plan attempt.
- **The failed request**: the recorded plan request of the rate-limited attempt: its brief record (the brief hash), its
  base plan (made from that brief) and its exact request bytes (its recorded digest).
- **Stored plan**: any plan proposal or adopted plan already kept in the song, and the plan shown in Plan review.
- **Send**: a request handed to the provider (counted at the provider).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Is the retry a new plan attempt or another turn of the failed one? → A: A new attempt with its own id, recorded with a
  link to the failed attempt (`retryOf`); the failed attempt keeps its stored "rate limited" result unchanged, because a
  finished attempt is never reopened.
- Q: Which request does Retry repeat when the rate limit hit a repair or continuation turn? → A: The attempt's first
  request (its turn 1 bytes, brief hash and base plan); the new attempt then runs its own repair turn if needed, as any
  attempt does.
- Q: Where is Retry offered? → A: As a button "Retry this step" (accessible name "Retry the rate-limited plan request")
  in the AI song flow panel beside "Continue offline", shown only while FR-002 holds.
- Q: Does Retry ask for consent again? → A: No extra dialog of its own; the request goes through the same consent,
  budget and privacy chain as any plan request, which asks when its own rules say so (FR-007).
- Q: Does a retry count as an automatic resend in the request records? → A: No; it is recorded as the person's action
  (the new attempt names the person's retry), so the "never resent automatically" rule and the uncertain-request rule
  stay as they are.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Retry only the rate-limited plan request (Priority: P1)

A musician asks the AI for a plan. The provider answers that too many requests were made. The studio says so and offers
"Retry this step" beside "Continue offline". Nothing is sent while the musician waits. When they press Retry, one plan
request goes out, the same one that was refused, and the brief and any plan already in the song stay as they were.

**Why this priority**: it is the whole acceptance; a retry that resends more, sends by itself or quietly re-saves an
edited brief breaks the promise that nothing is sent without the person and that every request is the recorded one.

**Independent Test**: `backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques` (mock provider that answers rate
limited once, then a valid plan; counted sends; no network).

**Acceptance Scenarios**:

1. **Given** a plan request answered "rate limited", **When** the musician does nothing (any wait, the flow refreshed,
   the panel shown again), **Then** the provider has received exactly 1 request and "Retry this step" is offered.
2. **Given** that state, **When** the musician presses "Retry this step", **Then** the provider receives exactly one more
   request (2 in total) whose bytes equal the failed request's, carrying the same brief hash.
3. **Given** the retry, **Then** the song holds the same brief records as before the retry (no new brief save), the
   base plan is the failed attempt's, and any plan proposal or adopted plan stored before is unchanged.
4. **Given** the Brief tab was edited after the failure, **When** Retry is pressed, **Then** the retry still sends the
   failed request (the edit is not sent and not saved by the retry); "Ask for a new plan" stays the way to send the
   edited brief.
5. **Given** the retried request succeeds, **Then** the flow shows the new proposal in Plan review as for any proposal.
6. **Given** the retried request is rate limited again, **Then** it stops again with Retry offered; nothing is sent until
   the next press (2 sends after one press, never 3).
7. **Given** a plan request that failed for another reason (refused, unreachable, too large, truncated), **Then** "Retry
   this step" is not offered for it.
8. **Given** a planted studio flow whose Retry skips the step (resaves the brief and starts from the Brief tab, or sends
   before the press, or sends twice), **When** the test runs, **Then** it rejects that flow.

### Edge Cases

- The song is closed and opened again after a rate-limited request: the request is known from the song's records, so
  Retry is offered again, and nothing is sent until it is pressed (no automatic contact on reopen).
- No provider is connected any more when Retry is pressed: nothing is sent and the flow announces the offline choice as
  today.
- The connection now points to a different provider or model than the failed request: Retry is refused with a message
  naming both labels (no silent switch); "Ask for a new plan" is the way to ask the new provider.
- After a reopen, the brief stored in the song no longer gives the same request (it was saved again with other
  content, or the request settings changed): Retry sends nothing and says the request can no longer be repeated
  unchanged; "Ask for a new plan" is the way on.
- Retry pressed twice quickly: the second press is ignored while the first request is in flight (busy rule).
- The song is read-only: Retry records nothing and sends nothing, with the same message as other plan requests.
- Cancel step during the retry: as for any plan request.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a plan request ends rate limited, the studio MUST send nothing until the musician presses "Retry this
  step" (no timer, no reopen, no refresh sends).
- **FR-002**: "Retry this step" MUST be offered only when the newest plan attempt in the song ended rate limited and
  nothing is in flight.
- **FR-003**: One press MUST send exactly one plan request, recorded before it is sent as a new plan attempt in the
  song's plan records (the same write-ahead rule as every plan request), linked to the failed attempt (`retryOf`) and
  marked as the person's retry; the failed attempt's stored result is not changed.
- **FR-004**: The retried request MUST carry the failed attempt's brief hash and base plan, and its bytes MUST equal the
  failed attempt's first recorded request (same digest), also when the rate limit hit a later turn.
- **FR-005**: The retry MUST NOT save the brief, MUST NOT read the Brief tab, and MUST NOT change any stored plan
  proposal or adopted plan.
- **FR-006**: The retry MUST go to the same provider label and model as the failed request; if the current connection
  differs, nothing is sent and the message names both. The retry itself never changes the provider, model or key: it
  uses the connection the person has set (plan requests record the provider label and model, not the key, and the
  studio changes no key on its own).
- **FR-007**: The retried request MUST pass through the same consent, budget and privacy chain as every plan request;
  a refusal by that chain sends nothing.
- **FR-008**: The status text after the failure MUST say the request was rate limited, that nothing is sent
  automatically, and that "Retry this step" repeats only that request.
- **FR-009**: Tests MUST use mock or scripted providers only; mocks never count as real models; no network.

### Key Entities

- **Rate-limited attempt**: the newest plan attempt whose result is a provider failure of kind `rate_limited`; holds the
  brief hash, base plan, provider label and request digest.
- **Retry request**: a new plan attempt whose first request has the same digest, linked to the rate-limited attempt
  (`retryOf`) and marked as the person's retry.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a rate-limited plan request, the provider's request count stays at 1 until Retry is pressed.
- **SC-002**: One press raises it to exactly 2, and the second request's digest equals the first's.
- **SC-003**: The song's brief records and stored plans are identical (by count and content) before and after the retry.
- **SC-004**: The planted skip-the-step flow is rejected (1 of 1).

## Assumptions

- "Stage" is a step of the studio's AI song flow; the AI plan step is the only step that sends a single request and
  stops on failure. Split proposed: retrying a rate-limited AI role in the Generate step (roles fall back offline role by
  role today) as its own feature in group R7-G025.
- Waiting for the provider's retry-after time is the musician's choice; the studio does not block the button on it
  (the stored failure keeps no retry-after time today).
- Provider-level automatic retries stay off in the studio (the connection sets them to zero); nothing here changes them.
- "Persist" in the ledger name means the failed request is kept in the song's records and retried from there, also
  after a reopen.
