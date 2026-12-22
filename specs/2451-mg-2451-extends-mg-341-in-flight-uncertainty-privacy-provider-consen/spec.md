# Feature Specification: In-flight uncertainty, three persisted states and the restored connection (extends MG-341)

**Feature Branch**: `feat/r7-g005-privacy` (spec folder `specs/2451-mg-2451-extends-mg-341-in-flight-uncertainty-privacy-provider-consen`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2451, rule-8 residual of the passed MG-341 (in-flight uncertainty), source R8-178. AC-1:
child/source request matching, sent preferences display, keyed provider resend, spend-pause partial material. AC-2: three
distinct persisted states and no automatic resend; a single uncertainty assertion does not cover all. AC-3: no resend; the
status updates the destination/connection status and correctly classifies the unreconciled attempt; restored service
versus stale connecting status." Lead brief: an uncertain request is shown as uncertain and is never resent
automatically. Started under owner decisions 311 and 323 (group R7-G005).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: What counts as a reopen in the tests? → A: A new workspace opened on the same store after the first is dropped, as
  the studio does after a restart; recovery then runs on the new one.
- Q: Which requests does the status note count? → A: The song's requests listed as unknown or response incomplete (the
  ones that may have been charged); never-sent requests are listed for the person but not counted in the note.
- Q: What does the refusal of a second retry say? → A: The existing `ws.journal.state` refusal, with the message naming
  the retry already made ("a retry already exists: <child id>"); nothing new is written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each unfinished request keeps its own state after a reopen (Priority: P1)

A musician's song holds three unfinished AI requests: one that was never sent, one that was sent with no known outcome,
and one whose answer arrived only in part. After the song is closed and opened again, each is still listed with its own
state, with the matching explanation and choices, and nothing is sent by the reopen, by recovery or by listing them,
however often these run.

**Why this priority**: the person decides about money and music from these states; a single "uncertain" bucket would
hide which ones may have been charged.

**Independent Test**: one test per state: create the state, reopen the workspace on the same store, run recovery and the
pending list twice, and check the state, the choices and that the send counter is zero.

**Acceptance Scenarios**:

1. **Given** a request recorded but never sent, **When** the workspace is reopened and recovered twice, **Then** it is
   listed as never sent (choices send, abandon; "Nothing was charged") and nothing is sent.
2. **Given** a request marked sent whose outcome never arrived, **When** the workspace is reopened and recovered twice,
   **Then** it is listed as unknown (choices retry, abandon; "may already have been charged") and nothing is sent.
3. **Given** a request whose answer was cut short, **When** the workspace is reopened and recovered twice, **Then** it is
   listed as response incomplete (choices retry, abandon) and nothing is sent.
4. **Given** all three in one song, **When** it is listed, **Then** there are exactly three entries with three different
   states.

---

### User Story 2 - The restored connection still shows the uncertain request (Priority: P1)

The provider was unreachable while a request was in flight. When the person presses Retry and the connection check
succeeds, the status shows the connection as connected again (not stuck at "connecting") and also says how many requests
have no known outcome and that they were not resent. The uncertain request stays uncertain until the person decides.

**Why this priority**: a restored connection must not read as "all fine" while a possibly charged request is unresolved,
and must not trigger a resend.

**Independent Test**: drive the connection status through outage, Retry, check and connected with one unknown request:
the text says connected and "1 request with no known outcome, not resent"; the transitions never resend; the request is
still unknown afterwards. Compare with the stale path (Retry pressed but the check not yet back): the text says
connecting and the same note.

**Acceptance Scenarios**:

1. **Given** one unknown request and a restored connection, **When** the status is shown, **Then** it reads connected
   with the model, plus the uncertain note, and never "connecting".
2. **Given** a Retry whose check has not come back, **When** the status is shown, **Then** it reads connecting with the
   same note; once connected it switches to connected.
3. **Given** zero uncertain requests, **When** the status is shown, **Then** the text is exactly as before this feature.

---

### User Story 3 - A retried request is matched to its child (Priority: P2)

A person retried an uncertain request once; the retry is a new request linked to the first. A second retry of the
same first request is refused and names the existing retry, so one decision never makes two new requests.

**Independent Test**: retry an unknown request, then retry it again: the second is refused with the existing child's id
in the message; one child exists.

### Edge Cases

- A never-sent request after a reopen stays never sent (no promotion to unknown).
- Recovery that runs twice changes nothing the second time.
- The uncertain note counts unknown and response-incomplete requests (both may have been charged); never-sent requests
  are not counted in it.
- The note uses singular and plural correctly ("; 1 request with no known outcome, not resent", "; 2 requests with no
  known outcome, not resent").

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Never sent, unknown and response incomplete MUST each persist across a reopen of the workspace and be
  listed with its own state, choices and explanation.
- **FR-002**: Reopening, recovery and listing MUST NOT send, resend or create any request, however often they run.
- **FR-003**: The connection status text MUST be able to carry the number of requests with no known outcome as "; N
  request(s) with no known outcome, not resent" after the existing text; with 0 the text is unchanged byte for byte.
- **FR-004**: After a successful check following an outage, the status MUST read connected (with the model), never
  connecting, and the uncertain requests MUST stay unknown or response incomplete.
- **FR-005**: No connection transition MAY resend a request or switch provider.
- **FR-006**: A second retry of a request that already has a retry child MUST be refused (existing code
  `ws.journal.state`) with a message naming the child ("a retry already exists: <child id>"); nothing is written.

### Out of scope (proposed split, a later id)

- Showing the preferences that were sent with each request (AC-1 "sent preferences display").
- A keyed idempotent resend where a provider supports idempotency keys (none of the shipped providers advertises one).
- Showing the partial material of a request paused by the spend limit on the task screen.

### Key Entities

- **Request outcome**: never sent, unknown, response incomplete (persisted; MG-341).
- **Uncertain count**: unknown plus response-incomplete requests of the song.
- **Retry child**: the request created by a retry, linked to its source.

## Success Criteria *(mandatory)*

- **SC-001**: 3 of 3 states persisted and listed distinctly after a reopen, each in its own named test.
- **SC-002**: 0 sends across reopen, two recoveries and two listings.
- **SC-003**: The restored-service text says connected and holds the uncertain note; the stale path says connecting; 0
  resends over all transitions.
- **SC-004**: The status text with 0 uncertain requests is byte-identical to the text before this feature.
- **SC-005**: A planted fault (an automatic resend on recovery, or a note that drops the count) makes the tests fail.

## Assumptions

- MG-341's journal states and choices are reused unchanged; this feature proves them per state and adds the status note.
- The studio's status indicator shows the core text; wiring the count into the indicator is the host's job and reuses
  the existing status label.
- Tests use the in-memory store and counting senders only; no provider, no network.
