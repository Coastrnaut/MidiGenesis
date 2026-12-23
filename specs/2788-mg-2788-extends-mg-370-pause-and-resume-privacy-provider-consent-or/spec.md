# Feature Specification: MG-2788 Resume never resends a single provider request

**Feature Branch**: `feat/r7-g009-privacy` (spec folder `2788-mg-2788-extends-mg-370-pause-and-resume-privacy-provider-consent-or`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2788 (extends passed MG-370 Pause and resume; group R7-G009, owner decisions 311 and 323). AC-1: resume must not resend single provider requests made outside a tool loop. Test backlog.r8_515.ac01, which must fail on a planted fault where resume re-sends the single request. AC-2 (legend and choice thumbnail matching the actual available screen) is a studio window part owned by another slot: out of scope here, reported as a proposed split."

**Dependency**: MG-370 (pause and resume, passed), MG-459 (session controls), MG-340/MG-341 (request journal: intents, unknown outcomes, the person's decision), MG-494 (durable tool loop; its turns are not in scope).

## Clarifications

### Session 2026-12-22

Each answer is a reversible default resolved without input (autonomous agent rule); none is an owner approval.

- Q: How does the check tell that nothing was sent on resume? → A: Three counts compared before and after resume: the calls of a
  counting mock sender handed to the only send path (the journal's dispatch with its single-use permit), the number of recorded
  requests of the session, and the number of dispatch marks; all three must be unchanged.
- Q: Which store does the check use? → A: The in-memory store only; MG-370 already proved in-memory and SQLite behave alike, and
  this id adds no store code.
- Q: What is the planted re-send? → A: A faulty resume step, built only inside the test, that after the person's resume retries
  the unresolved single request by itself and dispatches it through the counting sender; the same before/after comparison must
  flag it, and the check prints `planted fault (resume re-sends the single request): caught`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A paused song session resumes without sending its unfinished single request again (Priority: P1)

A musician's session asked a provider one single question for a task (one request, not a turn of a tool conversation). The answer
did not come back in full: the outcome is unknown, or the answer was incomplete. The musician pauses the session and later
resumes it. Resuming continues the session's other work, but the single request is not sent again: it stays in the list of
requests that need the musician's decision (retry or abandon), and nothing about it changes until the musician decides.

**Why this priority**: the request may already have been charged. Sending it again on resume could charge twice without the
musician's knowledge, which the offline-first, no-automatic-resend rule forbids.

**Independent Test**: Build a session with one single request whose outcome is unknown and one whose answer was incomplete.
Pause, then resume through the person's session controls. Count recorded requests, dispatch marks and sends before and after:
all are unchanged, both requests are still pending decisions, and dispatching either is refused.

**Acceptance Scenarios**:

1. **Given** a session with a single request whose outcome is unknown, **When** the person pauses and resumes the session,
   **Then** no new request is recorded, no dispatch mark is written, the sender is called 0 times, and the request is still
   listed as a pending decision with the choices retry and abandon.
2. **Given** a session with a single request whose answer was incomplete, **When** the person resumes, **Then** the same holds.
3. **Given** a resumed session, **When** anything tries to dispatch the unresolved single request, **Then** the dispatch is
   refused and nothing is sent.

---

### User Story 2 - After the application stops, reopening and resuming does not resend a request that was in flight (Priority: P1)

The application stopped while a single request was in flight (its dispatch was recorded, no answer was stored). The musician
opens the project again and resumes. Reopening marks the request as having an unknown outcome; resuming then requeues the
interrupted work but never sends that request again.

**Why this priority**: a crash is the most likely moment for a silent duplicate send.

**Independent Test**: Record a dispatched single request with no answer, simulate the stop, reopen the session, then resume
it. The request is now unknown, still a pending decision, the sender was called 0 times, and the number of recorded requests
is unchanged.

**Acceptance Scenarios**:

1. **Given** a single request in flight when the application stopped, **When** the session is reopened and resumed by the
   person, **Then** the request reads unknown, is a pending decision, and no request is sent or recorded.
2. **Given** that state, **When** the person explicitly chooses retry with the possible-duplicate-charge acknowledgement,
   **Then** exactly one new request is recorded (the person's decision, not the resume's), proving the refusal is not a
   permanent block.

### Edge Cases

- A single request recorded but never sent is abandoned when the pause is requested (MG-370 behaviour, unchanged); resume
  never revives it.
- Resume by an agent or the system is refused (only the person resumes), so it cannot send anything either.
- Several unresolved single requests in one session: none of them is sent on resume, and all stay listed.
- Tool-loop turns (MG-494) keep their own resume rules and are not changed by this feature.
- Resuming twice is refused the second time (nothing to resume) and sends nothing.
- Nothing in pause or resume deletes or changes the song or its stored candidates.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Resuming a paused or interrupted session MUST NOT send, dispatch or record again any single provider request of
  the session whose outcome is unknown, response incomplete, or in flight at a stop.
- **FR-002**: After resume, each such request MUST still be listed as a pending decision of the session, with its original
  outcome and choices (retry, abandon), until the person decides.
- **FR-003**: A dispatch of such a request MUST be refused after resume, and nothing MUST be sent, until the person's explicit
  decision creates a new request.
- **FR-004**: The rule MUST hold for both paths the person uses: the pause control directly and the session controls
  (pause, save and close, reopen, resume).
- **FR-005**: CTest `backlog.r8_515.ac01` MUST prove FR-001..FR-004 on synthetic in-memory sessions with a counting mock
  sender only (no provider, no key, no network), comparing sender calls, recorded requests and dispatch marks before and after
  resume, and MUST reject a planted fault in which resume re-sends the single request (the check prints
  `planted fault (resume re-sends the single request): caught`).
- **FR-006**: Nothing existing changes: stored songs, MG-370 results and the MG-494 tool-loop rules stay as they are.
- **FR-007**: Pause and resume MUST add no send path; consent before the first call and the person's explicit retry with its
  possible-duplicate-charge acknowledgement (MG-341) stay the only way an unresolved request is sent again.

### Key Entities

- **Single request**: one recorded provider request of a session task that is not a turn of a durable tool loop; it has a
  digest, a dispatch mark when it was sent, and an outcome (never sent, in flight, unknown, response incomplete, committed,
  failed, cancelled).
- **Pending decision**: an unresolved single request the person must retry or abandon; never decided automatically.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each of the three scenarios (unknown, incomplete, in flight at a stop), resume sends 0 requests and records 0
  new requests (3 of 3).
- **SC-002**: After resume, 100% of the unresolved single requests are still listed as pending decisions.
- **SC-003**: The planted re-send is detected (1 of 1).
- **SC-004**: The check opens 0 network connections and reads 0 keys.

## Assumptions

- The request journal and session controls from MG-340/341/370/459 are the authority; this feature proves and, where a gap is
  found, closes the rule without new interfaces.
- AC-2 of the ledger row (the thumbnail and legend of the resume choice matching the available screen) is studio window work
  in src/gui owned by another slot; it is proposed as a split and not built here.
- Synthetic fixtures are not evidence of any real run.
