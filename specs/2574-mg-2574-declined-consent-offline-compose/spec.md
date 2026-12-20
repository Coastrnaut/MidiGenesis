# Feature Specification: Declined consent suggests offline compose

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2574, a rule-8 addition to the passed MG-585 (online-offer default policy); source R8-301 (RR06-0011).
Ledger AC-1: the decline-to-offline-compose flow - the offer is shown, the person declines network consent at the
consent dialog, the studio suggests composing offline, the song is made offline, the status is offline and nothing is
sent (residual after MG-585; drafted "suggest offline compose after declined consent @ consent-dialog"). Ledger AC-2
(reopen: no key prompt, no repeated tour, prior song kept) and AC-3 (zero requests for level selection, guide opening
and project import) are proposed as a split under cycle-time rule 7 (see Assumptions); they are not part of this id's
delivered scope.

## Clarifications

### Session 2026-12-20

- Q: Should a declined consent also move the studio's AI status indicator to offline? → A: No separate status change; the indicator never left offline because nothing connected (no request was made), so "offline status" is checked as the indicator still reading offline plus the policy in Fallback (FR-002, SC-001).
- Q: Should the decline open the start screen again with its Compose offline button? → A: No; the AI song flow's existing Continue offline button is the suggestion shown at the moment of the decline, so the musician is not moved to another window (FR-003).
- Q: Is the new reason announced as well when the consent dialog is shown for a contextual AI action (not the song flow)? → A: Yes; the policy fallback is recorded in the shared route for every entry point, while the offline plan step applies to the song flow only (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Declining consent leads straight to offline composing (Priority: P1)

A musician sees the AI offer, has a Claude provider set up and asks the studio for an AI plan. The consent dialog asks
whether network use is allowed. The musician chooses "Do not allow". The studio says plainly that nothing was sent
because network use was not allowed, and suggests composing offline now with the built-in planner. The musician chooses
Continue offline and gets a plan made by the studio's own algorithms. The AI status shows the studio is offline, and no
request has left the computer.

**Why this priority**: today the decline ends in a generic "network use was not allowed; nothing is sent" with no
recorded fallback; the musician is not guided to the offline path the policy promises (MG-585: fallback always
announced).

**Independent Test**: in an offscreen studio window with a Claude provider configured and a planted consent prompt that
declines, ask for the plan; read the announcement, continue offline, and count requests and built provider chains.

**Acceptance Scenarios**:

1. **Given** the AI offer is shown (offer mode offered) and a Claude provider is configured without recorded consent,
   **When** the musician asks for an AI plan and declines consent, **Then** the online-offer policy records one fallback
   announcement with reason `consent_declined`, whose message says nothing was sent and suggests composing offline.
2. **Given** that decline, **When** the AI song flow shows the outcome, **Then** its status names the decline and the
   offline suggestion, and the Continue offline button is visible.
3. **Given** the decline, **When** the musician chooses Continue offline, **Then** a plan made offline is shown (plan
   source offline, its fallback reason naming the decline).
4. **Given** the whole flow, **When** it ends, **Then** 0 provider requests were recorded, 0 provider chains were built,
   the consent store holds no grant, the AI status indicator still reads offline, and the policy refuses contact until
   the musician asks for AI again.

---

### User Story 2 - The rule is one policy decision (Priority: P2)

Every front end that asks for consent uses the same policy step to record a declined consent, so the announcement text
is the same and never contains a key, prompt or provider message.

**Independent Test**: call the policy's decline step in each mode; check the mode change, the one announcement and the
refusal of contact.

**Acceptance Scenarios**:

1. **Given** the policy in Offered, Accepted or Connected mode for a provider, **When** consent is declined, **Then** mode becomes Fallback with
   one `consent_declined` announcement naming the provider and the offline suggestion; contact stays refused.
2. **Given** the policy already in Fallback for `consent_declined`, **When** consent is declined again, **Then** no second
   announcement is added.
3. **Given** the policy in Offline mode (the person chose offline), **When** a decline is reported, **Then** nothing
   changes.

### Edge Cases

- Declining consent and then asking for AI again: the consent dialog is asked again (a decline is not stored as a
  permanent refusal); the policy accepts again only on the musician's new request.
- A local loopback model that needs no consent: the dialog is not shown, so this flow does not apply.
- The musician closes the consent dialog instead of choosing: treated as "Do not allow" (the dialog grants nothing
  unless Allow is pressed).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The online-offer policy MUST have a fallback reason `consent_declined` whose fixed message says network use
  was not allowed so nothing was sent and the studio composes offline, and whose retry hint says to choose Continue
  offline now or allow network use the next time AI is asked for.
- **FR-002**: When the studio's connection route asks for consent and the answer is "Do not allow", it MUST record the
  `consent_declined` fallback in the session's online-offer policy (one announcement) and return an unavailable reason
  that names the decline and suggests Continue offline.
- **FR-003**: The AI song flow MUST show that reason in its fallback status and offer Continue offline (existing MG-585
  behaviour reused); the offline plan MUST carry the reason as its fallback reason.
- **FR-004**: No request MUST be sent and no provider chain built between the decline and the offline plan; nothing is
  resent automatically and no other provider is tried.
- **FR-005**: The decline MUST NOT be stored as consent or as a permanent refusal; the next AI request asks again.
- **FR-006**: The new reason MUST be included in the list of all fallback reasons, with a stable id, and announcements
  MUST contain no key, prompt or provider message text.
- **FR-007**: The policy rule MUST live in the Qt-free core.

### Key Entities

- **Fallback reason `consent_declined`**: the reason, its fixed message and retry hint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the decline flow, 1 `consent_declined` announcement, 0 requests, 0 chains, 0 consent grants, and 1
  offline plan; checked by the test `backlog.r8_301.ac01`.
- **SC-002**: With the MG-585 behaviour restored (decline gives only the generic unavailable text, no policy fallback),
  `backlog.r8_301.ac01` fails.
- **SC-003**: The existing online-offer, connection-flow and song-flow tests pass unchanged.

## Assumptions

- Proposed split (cycle-time rule 7): ledger AC-2 (reopen path with no key prompt, no repeated tour, prior song kept) and
  AC-3 (zero requests for level selection, guide opening and project import) each need their own offscreen journeys
  across the start screen, guided tour, level chooser and import paths; together they exceed the 3-hour limit. They are
  proposed as new ids extending MG-585 (lead to allocate); this id delivers AC-1.
- "Offer shown" means the session's online-offer policy is in Offered mode at the start (the start screen's offer).
- Tests use a planted consent prompt, a configured Claude provider without a key being used, and mock counters; no
  provider is contacted.
