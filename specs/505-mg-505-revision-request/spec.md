# Feature Specification: MG-505 Revision request

**Feature Branch**: `505-mg-505-revision-request`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-505 Revision request: Apply natural language or typed edit to candidate as new child. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Preserve parent and base; output validated. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-504 (preference feedback). Builds on stored candidates (MG-363), region
instructions (MG-453) and inline correction (MG-456: child candidates of the same task and base with a lineage link).
While comparing alternatives the musician wants to ask for a change to one candidate: either a typed edit applied
offline right away ("transpose bar 1 up 2"), or a request in words for a provider profile ("make the fill in bar 4
sparser"). The request text is the person's own and is saved in the song workspace before anything is sent or applied.
The result is always a new child candidate of the same task and the same base version; the original candidate and the
base version are never changed, and the result is validated against the region, the task's scope and every lock before
it is stored. Sending to a provider follows the existing durable path: the person's consent for that provider, an open
(not paused or ended) song session, a durable record that a request is about to be sent, and no automatic resend when
the outcome of a send is unknown. Only the region's own notes are sent; the person's annotation note and preference
reasons are added only when the person explicitly ticks them, and the exact text is shown first.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: How is the request stored before anything happens? → A: As the MG-456 correction request (region instruction plus request text, person only) followed by one revision record naming the route, profile, model label, payload fingerprint and what was included. A crash between the two leaves an ordinary correction request (still a saved prompt) and no revision record.
- Q: Who sends the provider request? → A: The host's existing provider path (consent gate, guarded transport, budget, audit). This feature records the send intent before handing over the exact payload and records the validated outcome after; it never opens a connection itself.
- Q: How is consent checked? → A: The person's confirmation for that provider is required at send time (the host's consent gate result is passed in); without it nothing is recorded and nothing is sent.
- Q: What if the candidate's annotation or choices change after saving? → A: The payload fingerprint no longer matches; sending is refused and the person saves the request again (so what was previewed is what is sent).
- Q: Which provider replies are accepted? → A: A structured role result whose note change, applied to the parent's music, stays in the region, then passes the task scope and lock checks on the base; anything else is a refused outcome with the first reason.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Typed edit as a new child (Priority: P1)

The musician selects a candidate, chooses bars 1-1 on the Bass, writes "raise the passing tone", picks Transpose +2 and
presses Save and apply. A new candidate appears; the original is unchanged and still approvable.

**Why this priority**: Acceptance - preserve parent and base.

**Independent Test**: The request is stored before the child; the child has the same task and base; the parent's
record, change and music are byte-identical; the main song is unchanged; a lineage link parent -> child exists.

### User Story 2 - Request in words for a provider (Priority: P1)

The musician writes a request, chooses a provider profile, sees the exact text that would be sent (region notes only,
plus anything they ticked) and its size, confirms consent and sends. The reply becomes a new child only if it stays in
the region, the task scope and every lock.

**Why this priority**: Natural-language path; output validated; minimized payload.

**Independent Test**: With a scripted reply (no real provider): payload holds only the region's notes and the request;
annotation note and preference reasons appear only when included; a send is refused without consent, in a paused
session, and when what would be sent differs from the saved request; a reply outside the region is refused and stores
nothing; a valid reply stores a child labelled with the provider profile and model.

### User Story 3 - Nothing lost, nothing resent (Priority: P1)

If the application stops after a request was sent but before its reply was stored, reopening shows the request as
"sent, outcome unknown - may have been charged"; it is never resent automatically, and resending needs the person's
acknowledgement.

**Why this priority**: Durable task path; no silent retry.

**Independent Test**: After a dispatch without a result, reopen shows the uncertain state; a resend without
acknowledgement is refused; with acknowledgement a second dispatch record is written.

### User Story 4 - Requests stay readable (Priority: P2)

Every request of a task is listed after reopening with its route, text, state (saved, uncertain, stored, refused,
failed), child and reason.

**Why this priority**: History and recovery.

**Independent Test**: Reopen lists all requests with identical states; read-only refuses changes.

### Edge Cases

- Empty request text, more than 2000 bytes, control characters other than line breaks, key-shaped text: refused.
- A region that does not resolve on the candidate (unknown track, bad bars): refused before anything is stored.
- Offline route without exactly one typed edit, or with a zero amount; provider route with a typed edit or without a profile: refused.
- An edit that touches a locked note or leaves the region, or equals the original: stored as a refused outcome; no child.
- A provider reply that fails (error) is recorded as failed with its code; no child.
- Agent actors cannot save, apply or send requests.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Only the person MAY save a revision request for a stored candidate: text (1..2000 bytes), a region (bars, tracks, optional chosen notes) and a route: offline with exactly one typed edit (a native transpose, velocity, remove or length change, or an exact note change), or a provider profile with a model label.
- **FR-002**: The request MUST be stored durably before any edit is applied or anything is sent.
- **FR-003**: The result MUST be a new child candidate of the same task and the same base version, linked to the parent; the parent's records and music and the base version MUST NOT change.
- **FR-004**: The result MUST be validated: inside the region on the parent's music, inside the task's scope and every lock on the base, and different from the parent; otherwise a refused outcome is recorded and no child is stored.
- **FR-005**: The provider payload MUST be minimized: the region's notes and context only, the request text, and the annotation note and preference reasons only when the person included them; its exact text, size and fingerprint MUST be viewable before sending, and a send MUST be refused when the payload differs from the saved request.
- **FR-006**: Sending MUST require the person's consent confirmation for that provider, an open song session (not paused, cancelled or completed) for session tasks, and a durable send record written before the request is handed to the provider path.
- **FR-007**: A request with a send but no recorded outcome MUST be shown as uncertain after reopening and MUST NOT be resent without the person's acknowledgement that it may have been charged.
- **FR-008**: Each request MUST end with at most one outcome (stored, refused, failed) and be listable with its state, also after reopening and on read-only workspaces.
- **FR-009**: A revision panel MUST let the person write the request, choose region and route, preview the payload, include personal records explicitly, save, apply or send, and see the task's requests, keyboard operable with spoken names.

### Non-functional Requirements

- **NFR-001**: Core part has no Qt and no network; the provider call is made by the host's provider path, never here.
- **NFR-002**: No real provider is contacted in tests; replies are scripted and labelled mock.

### Non-goals

- Multi-turn conversations with a provider; automatic retries; new provider adapters; tool use (MG-361/362).

### Key Entities

- **Revision request**: parent, text, region, route, profile/model, payload fingerprint, included personal records, time.
- **Send record**: request, payload fingerprint, rerun flag, consent.
- **Outcome**: request, stored / refused / failed, child, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, the parent is byte-identical after revision (0 differences) and every child has the parent's task and base.
- **SC-002**: 100% of refusals in the validation tables store no child.
- **SC-003**: 0 personal texts in a payload unless included; 100% of payload notes lie in the region.
- **SC-004**: 0 sends without consent, in a paused session, or with a changed payload; 0 automatic resends of uncertain requests.
- **SC-005**: After reopening, 100% of requests are listed with identical states; every panel control is keyboard reachable with a spoken name.

## Assumptions

- Inline correction (MG-456), region instructions (MG-453) and candidate storage (MG-363) are reused unchanged; their tests remain regression proof.
- The host connects the panel's send action to its existing provider factory (consent gate, budget, audit); tests use a scripted reply.
- The panel is standalone (undocked) until the shell hosts it.
