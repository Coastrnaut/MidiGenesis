# Feature Specification: Live batch route to the Claude API

**Feature Branch**: `feat/g-privacy-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3801, split from MG-1330 (decision 322). MG-1330 built the batch offer, the person's acceptance, the limits
and the booking, but no route that reaches a provider. This feature adds that route and connects the provider window to it.
It is built and tested only against a stand-in server on this computer. A real batch is a paid send: it needs the person's
opt-in, consent and cap, and the owner's approval of spend (decision 324).

## Clarifications

### Session 2026-12-21

Answered with documented defaults (no blocking questions, project rule); each default is the cautious choice.

- Q: Which provider answers to a submission count as a definite refusal? → A: Only the request errors (status 400 to 499 except
  408). A server error, a time-out answer, a redirect or anything unreadable is uncertain, because the batch may have been taken.
- Q: What are the size limits? → A: 64 KiB for a status or submission answer, 32 MiB for results, and at most as many result
  lines as a batch may hold (100).
- Q: How is a request booked that the provider cancelled or let expire? → A: At its worst case. The provider says it does not
  bill them, but the result line carries no proof of use; a request that failed with an error is booked at 0 as in MG-1330.
- Q: When does the window withdraw an offer? → A: On any change of a provider, consent, price or limit setting, and when the
  batch was sent. The person asks for a new offer.
- Q: Does the program delete the batch at the provider after collecting? → A: No, and the offer says so. Deleting is a
  separate, irreversible action nobody asked for.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One accepted offer is sent once (Priority: P1)

A person accepts a batch offer. The program sends the batch to the configured Claude address exactly once, under the same
protections as a normal request, and says what happened.

**Why this priority**: a second send costs money twice, and a send past the protections would leak data.

**Independent Test**: accept an offer against a stand-in that counts connections and requests.

**Acceptance Scenarios**:

1. **Given** an accepted offer, consent and a key, **When** it is sent, **Then** the stand-in gets one submission that holds
   every request under its own name, and the batch is recorded as submitted under the provider's batch name.
2. **Given** a sent offer, **When** the same offer is sent again, **Then** it is refused and the stand-in gets nothing more.
3. **Given** a stand-in that answers with a redirect to a second stand-in, **When** the batch is sent, **Then** the second one
   gets no connection.
4. **Given** the network off, an address that is not allowed, an unencrypted address outside this computer, no consent, no
   key, or a request for another model than the consent names, **When** the batch is sent, **Then** it is refused with that
   reason and no connection is made.
5. **Given** a provider that answers that the batch is not valid, **When** the batch is sent, **Then** it is reported as
   refused, nothing is booked, and no message holds the key.

### User Story 2 - A lost answer is never repaired by sending again (Priority: P1)

The connection breaks after the batch was handed over. The program cannot know whether the provider took it, says so, counts
it at its worst case and never sends it again.

**Why this priority**: silently sending again is the most expensive mistake a batch route can make.

**Independent Test**: a stand-in that takes the submission and then closes, stays silent, or answers something unreadable.

**Acceptance Scenarios**:

1. **Given** a stand-in that closes without an answer, **When** the batch is sent, **Then** the outcome is "uncertain", the
   worst case is booked, and the stand-in got the batch once.
2. **Given** a stand-in that never answers, **When** the time limit passes, **Then** the outcome is the same.
3. **Given** an answer that is unreadable, names no batch, or reports a server error, **When** the batch is sent, **Then** the
   outcome is the same.
4. **Given** an uncertain batch, **When** the person sends the offer again, **Then** it is refused as uncertain and the
   stand-in gets nothing more.

### User Story 3 - Results come only from the same address (Priority: P1)

The person collects the results. The program asks the address the batch was sent to, and no other, and gives each result to
the request it belongs to.

**Why this priority**: the provider's answer names an address for the results; following it blindly would send the key there.

**Independent Test**: a stand-in that gives results out of order, too large, damaged, or with an address on a second stand-in.

**Acceptance Scenarios**:

1. **Given** a batch still being worked on, **When** results are collected, **Then** the batch stays open and nothing is booked.
2. **Given** finished results in another order, **When** they are collected, **Then** each request gets its own answer and is
   booked with its own reported use.
3. **Given** a results address on another host, port or scheme, **When** results are collected, **Then** that address gets no
   connection, the reason is shown, and the batch stays open.
4. **Given** results larger than the size limit, with more lines than requests allowed in a batch, or with a line that cannot
   be read, **When** they are collected, **Then** none is used and the batch stays open.
5. **Given** results that name an unknown request, or one twice, **When** they are collected, **Then** none is used.
6. **Given** requests that failed, were cancelled or expired at the provider, **When** results are collected, **Then** each one
   is reported with that reason beside the ones that succeeded. A failed one is booked at 0, a cancelled or expired one at
   its worst case.
7. **Given** a batch sent to one address and a window now set to another, **When** results are collected, **Then** nothing is
   contacted and the reason is shown.

### User Story 4 - The offer says how long the provider keeps the data (Priority: P2)

Before accepting, the person reads how long the provider keeps the content of a batch, where that is stated and on which date
it was checked, because a batch is kept longer than a normal request.

**Why this priority**: acceptance without this fact is not informed.

**Independent Test**: read the offer; then offer through a route that gives no such statement.

**Acceptance Scenarios**:

1. **Given** the Claude batch route, **When** an offer is made, **Then** its text holds the time, the source and the check date.
2. **Given** a route that states no time, no source or no date, **When** an offer is asked for, **Then** it is refused and
   there is nothing to accept.

### User Story 5 - The provider window sends an accepted offer (Priority: P1)

In the provider window the person sees the offer, accepts it with a separate button, and later collects the results.

**Why this priority**: without it the route exists but no one can use it, and the window would still say it does not exist.

**Independent Test**: drive the window against the stand-in, with and without an accepted offer.

**Acceptance Scenarios**:

1. **Given** the window, **When** it opens, **Then** it does not say that batch sending is unavailable, and nothing is sent.
2. **Given** no offer on screen, or one that was refused, **When** the person looks at the send button, **Then** it is off and
   a send leads to nothing.
3. **Given** an offer on screen, **When** the person accepts it, **Then** the batch reaches the stand-in once and the window
   shows it as submitted; pressing again sends nothing.
4. **Given** an offer on screen, **When** the provider, model, address, opt-in, consent, prices or limits change, **Then** the
   offer is withdrawn and the send button is off.
5. **Given** a submitted batch, **When** the person collects, **Then** the window shows that it is still being worked on, or the
   result, and the session's use and cost include it.
6. **Given** "Show the payload before sending" is on, **When** the person accepts, **Then** the exact content is shown first and
   is sent only when approved.
7. **Given** no place to keep the batch record, **When** the person accepts, **Then** nothing is sent and the window says why.

### Edge Cases

- The provider's batch name is empty or has characters that do not belong in an address: treated as an unknown outcome.
- The results address holds a user name part, so that it only looks like the same host: refused as another host.
- The person withdraws consent after sending: collecting is refused until consent is given again; the worst case keeps counting.
- The program closes while a batch is open: the batch goes on at the provider, and its record names it. Finding it again is
  MG-3802.
- A key switched after sending: the provider answers that it does not know the batch; the batch stays open.
- Too many requests, bad requests and similar definite refusals are "refused"; server errors are "uncertain".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An accepted offer MUST lead to exactly one submission, and only through the program's one guarded network
  function: allowed hosts only, encryption outside this computer, no redirects, the body never sent again.
- **FR-002**: Every contact of the batch route (send, status, results, stop) MUST check the network mode, consent for the
  destination and model, and the key, in that order before connecting.
- **FR-003**: A definite refusal (status 400 to 499 except 408), or a batch that never left the program, MUST be reported as refused. Any other end without a
  readable acceptance MUST be reported as uncertain, booked at the worst case and never sent again.
- **FR-004**: No message, record or result of the route may hold the key.
- **FR-005**: Status and results MUST be read only from the address the batch was sent to. An address in the provider's answer
  is only compared, never contacted, when its scheme, host or port differs.
- **FR-006**: Status and results MUST have a size limit: 64 KiB for a submission or status answer, 32 MiB
  and 100 lines for results. A larger or unreadable answer is refused as a whole.
- **FR-007**: Results MUST be matched by request name. Order means nothing.
- **FR-008**: Every offer MUST state how long the provider keeps batch data, the source and the check date. Without all three
  the offer MUST be refused. The Claude statement also says that this program does not delete the batch there.
- **FR-009**: The provider window MUST send only an offer the person accepted there with the send button, which names the
  sending, and MUST NOT say that batch sending is
  unavailable.
- **FR-010**: Payload approval, when switched on, MUST cover the exact bytes of the batch.
- **FR-011**: The network MUST stay off by default; showing an offer MUST contact nothing.
- **FR-012**: Tests MUST use only stand-ins on this computer. No test or build step contacts a provider or reads a stored key.
- **FR-013**: A batch that is submitted and not booked MUST keep counting at its worst case for the window's normal requests
  as well, and its booked use MUST be part of the session totals.

### Key Entities

- **Batch route**: the connection to one provider address that submits a batch, reads its status and results, and asks to stop.
- **Retention statement**: how long the provider keeps batch data, the source and the check date.
- **Batch**: requests with names, the provider's batch name, its state and the address it was sent to.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `backlog.cap_0044.ac05_live_batch_one_guarded_submission` passes US1. It fails when a second submission or a
  followed redirect reaches a stand-in.
- **SC-002**: `backlog.cap_0044.ac06_live_batch_uncertain_not_resent` passes US2. It fails when the stand-in gets the batch twice.
- **SC-003**: `backlog.cap_0044.ac07_live_batch_results_same_host` passes US3. It fails when a planted results address on
  another host is contacted.
- **SC-004**: `backlog.cap_0044.ac08_batch_offer_states_retention` passes US4. It fails when an offer without the statement can
  be accepted.
- **SC-005**: `backlog.cap_0044.ac09_studio_control_uses_live_route` passes US5. It fails when the window still says
  unavailable, or sends without an accepted offer.

## Assumptions

- The provider's documentation was read on 2026-12-21: batch request and response data are stored for up to 29 days after
  creation; results can come back in any order; a batch can take up to 24 hours. The facts carry their source and date.
- The window's batch is the connection check, the one request it can make itself. Song work with several requests can use the
  same route later.
- The window needs a place to keep the batch record. MG-3802 supplies the song workspace; here the window takes any given place.
- Batch prices are not assumed to be lower (MG-1330).

## Out of scope

- A real batch, and any statement that the route works with the real provider: that needs an approved paid run.
- Finding a batch again after a restart (MG-3802).
- Deleting a batch at the provider.
- A stop button in the window. The route can ask the provider to stop; the window offers sending and collecting.
