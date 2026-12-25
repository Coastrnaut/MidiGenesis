# Feature Specification: Every request follows the person's limits and is entered in the song's cost record, or the cost view says that it is not

**Feature Branch**: `fix/mg-4286-4287-every-page`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4287 (cost faults, found while MG-4280 was written). MG-4280 made Generate > Compose follow the limits of the
Provider studio and enter each request in the song's cost record. Four other places do not do both. "Test connection" in the
Models panel follows no limit and enters nothing. The Provider studio's status check follows the limits and enters nothing. Its
batch follows the limits and keeps its own record, but the view "Cost and tokens" does not say that batches are missing there. The
Composer session enters its requests, but counts its limits anew at every run.

## Clarifications

### Session 2026-12-23 (documented defaults; nobody was asked)

- Q: Are the batches entered in the song's cost record, or named as not included? → A: Named. They have their own record, written
  before sending, and the Provider studio counts them; a second entry would count them twice (FR-006, Assumptions).
- Q: Where does the connection test go, and does it belong here? → A: To the configured local endpoint: a server on this computer
  or an approved server on the local network (research R161; src/gui/panels.cpp:1025-1031). A non-loopback endpoint is billable,
  so the test takes the studio's prices and the recorded approval for an unpriced billable endpoint. It belongs here: a request to a
  local model in Compose follows the limits and is entered too, so the test does the same (FR-003). (Corrected 2026-12-24 under the
  lead's ruling for research R161; the earlier answer said it only reaches this computer.)
- Q: From when does the count of the Composer session run? → A: From the opening of the window, as in Compose; it is not reset by a
  new limit, by opening a song or by a cancelled run (FR-001, Edge Cases).
- Q: Does the limit "requests per session" of the Models panel also hold for the Composer session now? → A: No. This feature is about
  the limits of the Provider studio; that other limit is reported as an open point (Assumptions).
- Q: What does the person read when the entry cannot be written? → A: One sentence of the same page that says it could not be entered in
  the song's cost record and that nothing was sent (FR-004).

### Session 2026-12-24 (lead ruling B, group 19)

- Q: Does a Composer session run check its whole plan against the limits before it sends anything? → A: No. A run sends the
  requests that fit within the limits and then stops (MG-833 stays as it is). No refuse-before-send gate for a whole run is built.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My limit holds over all runs of the Composer session (Priority: P1)

The person sets a request limit of 1 in the Provider studio and starts the Composer session with the provider twice. One request is
sent in all. The second run goes on offline, and its log names the limit.

**Why this priority**: these requests can be paid ones, and a limit that starts again at every run is no limit.

**Independent Test**: the studio window offscreen, two runs of the session panel, a scripted MOCK model counts the requests.

**Acceptance Scenarios**:

1. **Given** a request limit of 1, **When** the person runs the session twice with Claude or with a local model, **Then** 1 request
   is sent in all and the second run's log names the limit.
2. **Given** the limit was reached, **When** the person raises it by one and runs the session again, **Then** exactly 1 more request
   is sent.
3. **Given** no limit, **When** the person runs the session twice, **Then** both runs send as before.

---

### User Story 2 - The status check is entered in the song's cost record (Priority: P1)

The person presses Check status in the Provider studio while a song is open. The view "Cost and tokens" shows this request with its
tokens and its estimated cost.

**Why this priority**: the check is a paid request, and the song's record shows less than was spent.

**Independent Test**: the button, then the song's record while the request is on its way and after it.

**Acceptance Scenarios**:

1. **Given** an open song, **When** the person presses Check status, **Then** the record holds an open entry before the request is
   sent, and the reported tokens and cost afterwards.
2. **Given** the record cannot be written, **When** the person presses Check status, **Then** nothing is sent and the last-check line
   says so.

---

### User Story 3 - The connection test follows my limits too (Priority: P2)

The person presses Test connection in the Models panel. The request follows the limits and is entered in the song's record like every
other request to a local model.

**Why this priority**: this test goes to a server on this computer or to an approved local-network server, which can be billable; it is the only request without
a limit and without an entry, and the person counts on both.

**Independent Test**: the button pressed twice with a request limit of 1.

**Acceptance Scenarios**:

1. **Given** a request limit of 1, **When** the person presses Test connection twice, **Then** 1 request is sent, and the second result
   says that nothing was sent and names the limit.
2. **Given** an open song, **When** the person presses Test connection, **Then** the record holds 1 entry for it.
3. **Given** the record cannot be written, **When** the person presses Test connection, **Then** nothing is sent and the result says so.

---

### User Story 4 - The cost view says what it does not include (Priority: P2)

The person sent a batch from the Provider studio and opens "Cost and tokens". The view says that batch requests are not included and
where they are counted.

**Why this priority**: a view of costs that silently leaves paid requests out misleads.

**Independent Test**: the text of the view in the studio window, and the song's record after a batch.

**Acceptance Scenarios**:

1. **Given** the studio is open, **When** the person opens "Cost and tokens", **Then** its note says that batch requests from the
   Provider studio are not included and that the Provider studio counts them.

### Edge Cases

- Claude Code is the chosen AI: its sends go by its own usage guard, as before, and are not entered; a request that a limit or
  the record stopped is not sent again by itself.
- No song is open: the limits hold, nothing is entered. There is no record to enter it in; this is so for every other request too.
- A cost limit is set and the model has no price: nothing is sent, as for every other request.
- The person changes from Claude to a local model between two runs of the Composer session: each way has its own count, as in
  Generate > Compose.
- A run of the Composer session is cancelled: what it used until then counts.
- A song is opened after a run without one: the count goes on, and the next request is entered in that song. (A window keeps the song it
  opened.)
- A request that the person approved above a limit in the Provider studio: stays as it is, and is entered.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The limits of the Provider studio MUST hold over all runs of the Composer session since the window was opened, counted
  apart for Claude and for a local model. A changed limit MUST NOT start the count again.
- **FR-002**: The Provider studio's status check MUST be entered in the open song's cost record before it is sent, and completed with
  the reported use.
- **FR-003**: The Models panel's connection test MUST follow the limits of the Provider studio, counted over all tests since the
  window was opened, and MUST be entered in the open song's cost record before it is sent.
- **FR-004**: When the entry cannot be written, the status check and the connection test MUST send nothing and MUST say that the
  request could not be entered in the song's cost record and that nothing was sent.
- **FR-005**: A connection test that a limit stopped MUST say that nothing was sent and MUST name the limit's reason; it MUST NOT say
  that the connection failed.
- **FR-006**: The view "Cost and tokens" MUST say that batch requests from the Provider studio are not included and where they are
  counted.
- **FR-007**: No request is sent again by itself, and no approval is assumed.
- **FR-008**: The routes of Claude Code MUST stay as they are; they have their own usage guard.
- **FR-009**: The acceptance tests MUST go the person's way through the window with invented keys and a MOCK, and MUST fail when a
  place counts anew or enters nothing again (planted faults).

### Key Entities

- **Limits**: requests, tokens and cost, set in the Provider studio (Cost and budget).
- **Song's cost record**: one entry per request, written before it is sent; shown in "Cost and tokens". An entry holds the page, the
  kind of provider, the model, tokens and cost; never a text of the person or a key.
- **Batch record**: the Provider studio's own durable record of a batch, kept in the song's folder and counted at the highest possible
  cost until its results are read.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a request limit of 1, two runs of the Composer session send 1 request in all, for Claude and for a local model.
- **SC-002**: Each status check and each connection test with an open song adds exactly 1 entry, which is there before the request is
  sent.
- **SC-003**: With an unwritable record, 0 requests are sent by the status check and by the connection test.
- **SC-004**: With a request limit of 1, two connection tests send 1 request.
- **SC-005**: The cost view names the batch in 1 sentence.
- **SC-006**: The existing tests of these places pass unchanged.

## Assumptions

- Batches stay out of the song's cost record: they have their own durable record in the song's folder, written before sending, and
  the Provider studio counts them against the limits. Entering them twice would count them twice.
- Retry in the status bar and Test key ask for a list of models. That costs nothing and is no message to a model, so it is not entered.
- The other pages that send are not changed. The Create page and the AI verb panel already follow the limits and enter each request
  in the song's cost record before it is sent; Generate > Compose does so since MG-4280.
- Each page keeps its own count of the limits, as before; one count for the whole studio is not part of this feature.
- The Models panel has a limit of its own, requests per session. The Composer session does not follow it today; that is not part of this
  feature and is reported.
- Public pages that name this behaviour: the AI composer guide (limits, "Reserve before sending", "Where the limits hold", and the
  budget chapter). Another branch is rewriting it, so this feature names the sentences that change and does not edit them.
