# Feature Specification: Spend safety: limits, cost panel and request journal on every AI path

**Feature Branch**: `feat/mg-833-spend-safety`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-833 (R6-257) Spend safety: limits, cost panel and request journal on every AI path. Why: theme T33 (End-user reliability); informs paper reasons C12-R1, C11-R3 (moves no claim reason). Who: the person using the MidiGenesis studio GUI. Behaviour: the limits the person sets hold on every AI path and the spend shown is the spend made. Acceptance scenarios: with a scripted priced provider: a composer request beyond the session cost limit is refused before sending; after two scripted requests the cost panel shows their summed cost; a single-request role call leaves an intent record before the scripted send and an uncertain record when the save fails; zero real provider calls; tests named here pass. Failure that must be detectable: a composer request passes a set limit, the panel shows zero after spend, or a role request has no record before sending."

**Source**: RP-178 audit findings F5-04, F5-05 and F5-06 (`docs/lab/eng-support/bug-audit/area-5-orchestration.md`); Round 6 plan entry MG-833 (R6-257).

## Clarifications

### Session 2026-12-04

- Q: Owner spend rules? → A: Unchanged and enforced on more paths; no new spend, 0 USD in tests (FR-003, FR-010).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-010).
- Q: What does "session" mean for the Provider Studio limits on the AI paths? → A: One provider connection: one composer session run, or the AI song flow's connection until its settings or limits change; each entry point alone never passes a limit (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The limits set in Provider Studio hold for AI composition (Priority: P1)

The person enters prices for their model and a session cost limit, a request limit or a token limit in the Provider
Studio "Cost and budget" box, then composes with AI (the Composer session or Compose with AI). Every request those
paths would send is checked against the limits first: a request whose worst-case cost (from the person's prices) or
whose request or token count would pass a limit is refused before anything is sent, and the person is told which
limit stopped it.

**Why this priority**: today the limits apply only to the Provider Studio's own test request; AI composition runs with
no limit and no price at all, so the person's cap does not protect them (F5-04).

**Independent Test**: `gui.r6_composer_respects_session_limits` sets the limits in the studio settings, connects a
scripted priced provider through the studio's provider pipeline and starts composer sessions; it counts what reaches
the scripted provider. No network, no real provider.

**Acceptance Scenarios**:

1. **Given** a session cost limit and prices under which one request's worst-case cost passes the limit, **When** the
   person starts a composer session that uses the provider, **Then** no request reaches the scripted provider and the
   session reports a budget refusal (cost) for its provider requests.
2. **Given** a request limit of 1 and a composer session allowed 4 provider calls, **When** the session runs, **Then**
   exactly 1 request reaches the scripted provider and the later requests are refused before sending (requests).
3. **Given** no limit is set (all 0 = unlimited), **When** the same composer session runs, **Then** more than one
   request reaches the scripted provider (negative control: the limits, not the pipeline, stopped the requests above).
4. **Given** the AI song flow's provider connection and limits set in Provider Studio that are stricter than the
   connection's derived request and token parameters, **When** the flow's connection is built, **Then** the stricter
   value of each limit applies, and a change of the Provider Studio limits takes effect for the next request.
5. **Given** saving the song is failing, **When** the person starts a composer session that uses the provider,
   **Then** the session does not start, nothing reaches the scripted provider and the status names the save failure.

---

### User Story 2 - The Cost and tokens panel shows what was spent (Priority: P1)

After AI composition the person opens the Cost and tokens panel to check spend. It lists every provider request the
studio made for this song, with its role, its reported tokens and its cost estimate from the person's prices, and the
totals line adds them up. It never says "Nothing has been spent" after requests were made.

**Why this priority**: today the panel says nothing was spent after real provider work, because the studio's AI paths
never record their requests in the song's ledger (F5-05). A false zero is worse than no number.

**Independent Test**: `gui.r6_cost_panel_shows_spend` runs a composer session in a song workspace with a scripted
provider that reports usage, then refreshes the panel. No network, no real provider.

**Acceptance Scenarios**:

1. **Given** a song workspace, prices for the model and a scripted provider that reports token usage, **When** a
   composer session makes two provider requests and the panel is refreshed, **Then** the panel lists two recorded
   attempts and its totals show the sum of the two requests' costs computed from the reported usage and the prices.
2. **Given** that spend, **When** the panel is shown, **Then** it does not say "Nothing has been spent".
3. **Given** a recorded attempt whose answer was never recorded (the studio stopped while it was in flight), **When**
   the song is opened again, **Then** the panel shows that attempt as uncertain and still counts its reserved cost; it
   is never resent.
4. **Given** the panel, **When** the person uses only the keyboard, **Then** the period box, the refresh button and
   both tables are reachable with Tab and carry screen-reader names (no new control is added without them).

---

### User Story 3 - Every role request is recorded before it is sent (Priority: P1)

Every AI role request, including a role that asks its model once without tools, is written to the song's record
before it is sent, with the role that made it. If that record cannot be saved, nothing is sent. If the answer cannot
be recorded after sending, the record stays open and is flagged uncertain when the song is opened again, so the
person learns that a paid request may have been processed.

**Why this priority**: the Round 3 rule "save before requests, pause billable work on save failure, never auto-resend
uncertain requests" holds today only for the durable tool loop; the single-request path sends unrecorded (F5-06).

**Independent Test**: `core.r6_role_request_journalled` runs a single-request role call through the recording layer
with a scripted provider and a planted save failure, Qt-free. No network, no real provider.

**Acceptance Scenarios**:

1. **Given** a single-request role call (no tools) through the recording layer, **When** the scripted provider
   receives the request, **Then** a record of that request already exists, names the calling role and is marked sent.
2. **Given** the same call, **When** the answer arrives, **Then** the record is closed as completed with the reported
   tokens and the cost from the prices.
3. **Given** the record cannot be saved before sending (planted save failure), **When** the role asks its model,
   **Then** nothing reaches the scripted provider and the role's failure says nothing was sent.
4. **Given** the save fails after the request was sent (the answer cannot be recorded), **When** the song's records
   are recovered on reopen, **Then** the request is marked uncertain, stays charged at its reservation and is not
   resent.

---

### Edge Cases

- A cost limit with no price for the model: the request is refused before sending (the cost cannot be bounded), never
  sent as if free.
- No song workspace is attached (legacy file mode): requests are still limited; there is no ledger to record into, so
  the panel says no song workspace is open (unchanged text) rather than claiming zero spend.
- A request refused by a limit is not recorded as spend (it was never sent).
- The ledger cannot be opened from the worker thread (disk fault): nothing is sent; the role falls back with
  "nothing was sent".
- Limits changed in Provider Studio while a composer session runs: they apply from the next session; the AI song
  flow's cached connection is rebuilt when they change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The composer session's provider requests MUST be checked against the Provider Studio request, token and
  cost limits and priced with the Provider Studio prices before sending; a request that would pass a limit is refused
  before anything is sent.
- **FR-002**: The AI song flow's provider requests MUST be checked against the stricter of each Provider Studio limit
  and the connection's derived parameters (a limit of 0 means unlimited, so the stricter of 0 and n is n), with the
  Provider Studio prices; a change of those limits applies to the next request.
- **FR-003**: No automatic resend is introduced: a limit refusal or a recording failure is final for that request and
  the rate-limit retry stays off on these paths. No new failure or exit codes are introduced: refusals reuse the
  existing budget and recording failure codes.
- **FR-004**: With a song workspace attached, every provider request of the composer session and the AI song flow
  MUST be recorded in the song's provider ledger before it is sent (with the calling role, the provider kind and the
  model) and closed with its outcome, reported tokens and cost estimate after the answer.
- **FR-005**: The Cost and tokens panel MUST list those recorded requests and total their costs; it MUST NOT state
  that nothing was spent when recorded requests exist.
- **FR-006**: When the record cannot be saved before sending, the request MUST NOT be sent and the failure MUST say
  nothing was sent.
- **FR-007**: A recorded request whose outcome was never recorded MUST be marked uncertain when the song is opened
  again, stay charged at its reservation and never be resent automatically.
- **FR-008**: A composer session that would use the provider MUST NOT start while saving the song is failing; the
  status names the save failure and nothing is sent.
- **FR-009**: Every request made by a role (single request or tool loop) MUST carry the role name into its record.
- **FR-010**: The feature's tests MUST use scripted providers only: zero real provider calls, zero outbound
  connections, 0 USD.
- **FR-011**: The Qt-free core MUST stay Qt-free; the recording and limit logic used by roles lives in the core.
- **FR-012**: Records hold labels, opaque ids, token counts, cost estimates and codes only: no prompts, answers,
  credentials or personal paths.
- **FR-013**: Refusal and save-failure messages are plain text in the existing status texts (not colour alone) and
  name the cause (the limit, "nothing was sent", the save failure).

### Key Entities

- **Studio spend limits**: the person's request, token and cost limits and their price row (Provider Studio).
- **Provider attempt record**: one request in the song's provider ledger: budget period, role, provider kind, model,
  state (reserved, dispatched, completed, failed, uncertain), reserved and reported tokens, cost estimate.
- **Budget period**: the ledger label that groups one studio window's requests in the song; shown in the panel's
  period box.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a cost limit below one request's worst-case cost, 0 requests reach the scripted provider from a
  composer session (scenario US1-1).
- **SC-002**: With a request limit of 1, exactly 1 request reaches the scripted provider from a composer session
  allowed 4 calls (US1-2).
- **SC-003**: After two scripted requests the panel shows 2 recorded attempts and a total equal to the sum of their
  costs to the micro-unit (US2-1).
- **SC-004**: In 100% of single-request role calls through the recording layer, the record exists at the moment the
  scripted provider receives the request (US3-1); with a planted save failure before sending, 0 requests are sent
  (US3-3); with a save failure after sending, 1 record is uncertain after recovery (US3-4).
- **SC-005**: The three named tests `gui.r6_composer_respects_session_limits`, `gui.r6_cost_panel_shows_spend` and
  `core.r6_role_request_journalled` pass in the Release build with 0 real provider calls and 0 USD.

## Assumptions

- "Session" for the limits means one provider connection: one composer session run, or the AI song flow's connection
  until its settings or limits change. The two entry points are limited separately (each one alone never passes a
  limit); one shared studio-wide running total is out of scope.
- The ledger period is recorded without limits of its own (record only); the limits are enforced from the Provider
  Studio values on each request, so changing them never leaves a stale durable limit.
- The worker that runs a composer session records through its own connection to the song's store.
- The person's prices are entered by them; no prices are shipped (unchanged rule).
- Real provider runs are out of scope; scripted providers prove the behaviour.
