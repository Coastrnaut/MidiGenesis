# Feature Specification: An unstored first answer says that a request was sent

**Feature Branch**: `feat/mg-4998-4999-claude-wait`
**Created**: 2026-12-26
**Status**: Draft
**Input**: MG-4998 (research JPEND/UUU.md:108-110). When the first paid answer of an AI context action cannot be stored, the
window says only "Not created: <reason>". The person does not learn that a request went out, that its answer arrived and
is lost, or that it may be charged.

## Clarifications

### Session 2026-12-26

Autonomous run: each answer is the recommended option, a reversible default.

- Q: What are the exact sentences for one and for several requests? → A: Replaced on 2026-12-31, see below and FR-001, FR-002.
- Q: Does the Create button stay available afterwards? → A: Yes, as today; the sentence already says nothing is sent
  again by itself, and pressing Create is the person's own new request.
- Q: Which answers count as "arrived"? → A: Those that wait in the window (MG-4448); the window needs no count of its own.

### Session 2026-12-31 (taken over onto today's main)

MG-4448 and MG-4400 have landed since: an answer that arrived and can't be stored stays in the window with "The AI's answer arrived but is not stored in the song: <reason>. It is only in this window. Store the answer tries again; nothing is sent again." The first
draft's own sentences for that case are dropped; this feature puts the number of requests and the charge in front of main's sentence.

- Q: Where does the number come from? → A: From the count of requests that really left. A request that a limit, a consent or a lock stopped before it left is not in it. When the connection gives no count, every started one counts.
- Q: What is said when no answer waits in the window but the end of the action can't be stored? → A: "<N> were sent …; nothing is sent again by itself. The action's result could not be stored: <reason>".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I learn that a request was sent and may be charged (Priority: P1)

**Why this priority**: the request has gone out and may cost money; "Not created" reads as if nothing happened, so the
person may press Create again and pay twice.

**Independent Test**: an AI context action with a stand-in model whose first answer arrives while storing it fails.

**Acceptance Scenarios**:

1. **Given** an AI action whose first answer arrives but cannot be stored, **When** the action ends, **Then** the window
   says that 1 request was sent to the AI and may be charged, that its answer arrived but is not stored in the song, and why,
   and that nothing is sent again by itself; "Not created" is not shown, and the model was asked exactly once.
2. **Given** the same with more than one request sent before the failure, **When** the action ends, **Then** the
   sentence gives the number with the plural form ("2 requests were sent ...").
3. **Given** a request was sent but no answer arrived before storing failed, **When** the action ends, **Then** the window
   says the request was sent and may be charged and that the action's result could not be stored, and why, without saying an
   answer arrived.

### User Story 2 - Nothing sent, nothing changes (Priority: P2)

**Why this priority**: a message about charges where nothing was sent would alarm the person for no reason.

**Independent Test**: the offline route, or a refusal before any request, with a store that fails.

**Acceptance Scenarios**:

1. **Given** an action on the offline route (no request), **When** storing fails, **Then** the window says
   "Not created: <reason>" as today.
2. **Given** an action refused before any request, **When** it ends, **Then** the window says "Not created: ... Nothing was
   sent." as today.

### Edge Cases

- The answer of a later request fails after earlier ones were stored: the existing "listed / unfinished" message
  (MG-4400) is shown as today; this feature covers only the case where nothing was stored.
- Nothing is sent again by itself in any case; the Create button behaves as today, and pressing it again is the person's
  own new request.
- The reason is the store's own message, shown in full.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When an answer of an AI context action arrived and is not in the song, the window MUST say "1 request was sent to the AI and may be charged." (or "N requests were sent to the AI and may be charged.") before the sentence of MG-4448
  about the answer, which gives the reason and says that nothing is sent again.
- **FR-002**: When no answer waits in the window and the action's end can't be stored, the window MUST say "1 request was sent to the AI and may be charged; nothing is sent again by itself. The action's result could not be stored: <reason>"
  (plural as above), never "Not created", and MUST NOT say that an answer arrived. Refused answers that are kept are named after the reason, as before.
- **FR-003**: When no request was sent, the window MUST keep "Not created: <reason>" (and the existing "Nothing was sent."
  refusals) unchanged.
- **FR-004**: No route may send a request again by itself because of this change; the core action, its error code and its
  count of sent requests stay unchanged.
- **FR-005**: Each acceptance scenario MUST have a test with a stand-in model and a store whose write fails, and a plant:
  "Not created" with the reason alone after a sent request (US1), and the charge sentence after no request (US2).

### Key Entities

- **Request count**: the number of requests the action sent to the model.
- **Waiting answers**: the answers that came back and are not in the song (MG-4448).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every test where a request was sent and nothing was stored, the window text names the number of requests
  and the possible charge, and never begins with "Not created".
- **SC-002**: In every test where no request was sent, the window text is the same as before this change.
- **SC-003**: The model is asked exactly as many times as before this change in every test (no extra request).

## Assumptions

- Tests use a stand-in model and a temporary store; no real provider and no real `claude` is run.
- The new sentences are default wording listed for the owner.
- The core behaviour (MG-4400 firstStoreFails: error ws.store.io, one request) stays as it is.
