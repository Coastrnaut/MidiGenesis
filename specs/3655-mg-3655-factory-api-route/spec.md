# Feature Specification: Claude API route for Create beside the CLI route (MG-3655)

**Feature Branch**: `feat/mg-3660-factory-route` (song factory drop 1, with MG-3660)

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3655 Song factory: Claude API route for Create beside the CLI route. AC-1 Create can send
through the configured Claude API provider with the same exact preview, consent, budget, TLS/host allowlist, redaction
and per-call record (model, usage, tokens, cost) as other API calls. AC-2 the provider path is part of the arm label; CLI
and API results are never pooled and never switched silently; no automatic resend. AC-3 a spend refusal stops the route
and is recorded. AC-4 tests with a mock provider only (mocks never count as real models); zero outbound connections in
tests." Design: eng-song-factory-proposal section 3.4 (owner decision 195). Safety input: eng-r8-p2 (key pinning, the
uncertain call record).

## Background

MG-3589 added the AI verbs (Create, Regenerate and the others) and MG-3588 the Claude Code CLI route that sends them. The
Claude API, which the studio already uses for its other AI work, has no route for the verbs: with the Claude API chosen,
Create has no backend. This feature adds that route. It sends the same request as the CLI route through the studio's
existing Claude API connection and keeps every rule the other API calls keep.

Divergence (predecessor not built): MG-3654 (the versioned prompt sheet) is not built yet. The route sends the request
text that MG-3589 Create already builds and records the sheet as `create-v1`. When MG-3654 lands, its sheet id replaces
`create-v1` in the same record field.

## Clarifications

### Session 2026-12-17

Autonomous run: each question was resolved with the recommended default (reversible lead decision under the standing
overnight and autonomy rules).

- Q: Does a stopped route stay stopped after the studio restarts? → A: No; the stop holds for the route session (until
  the person chooses the Claude API again or the studio restarts). The refusal stays in the call record and the journal,
  and the next session uses the same single key, never another one.
- Q: What label names the pinned key of the studio's Claude API connection? → A: `studio`, the name of its one stored
  credential; a chain with a multi-key ring is refused rather than pinned.
- Q: How is the worst-case cost estimated before the send? → A: the studio's existing input-token estimate (characters
  divided by 2, rounded up, plus 16 per turn), plus the answer limit as output tokens, priced from the studio's price
  table; a model without a complete price is refused `route.api.unpriced`.
- Q: What happens to the reservation of a cancelled or unanswered call? → A: It stays held as uncertain in the journal
  (settled `uncertain`); it is never released automatically and the call is never resent.
- Q: Which cap does the per-song consent name? → A: The Provider Studio's per-session cost limit in USD; when no limit
  is set the route is not available (`route.api.no_cap`), because a send with no cap is not allowed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Create a song through the Claude API (Priority: P1)

A person who connected the Claude API with their key chooses it as the AI for the verbs, types a description and presses
Create. They see the exact text that will leave the computer, the model, the key's label and the worst-case cost against
the cap. On the first send for this song they are asked once to allow the Claude API for this song, naming the model
and the cap. After they confirm, one request is sent and the reply is applied like a CLI reply.

**Why this priority**: Without it the API choice cannot create a song at all (the MG-3660 gap 1).

**Independent Test**: With the scripted mock provider as the API route, prepare Create, confirm, and check that one
request was sent with one user turn and no tools, a budget reservation exists in the journal before the send, the call
record was opened before and closed after, and the reply was applied.

**Acceptance Scenarios**:

1. **Given** the API route is chosen with the mock provider and the song has consent, **When** the person confirms
   Create, **Then** exactly one request is sent, it holds one user turn equal to the previewed text and no tools, and
   the reply is applied.
2. **Given** no consent for this song, **When** the person confirms Create, **Then** they are asked to allow the Claude
   API for this song (model and cap named); declining sends nothing and records nothing as sent.
3. **Given** a consent recorded for another model or another cap, **When** the person confirms Create, **Then** they are
   asked again; the old consent does not cover the new model or cap.
4. **Given** the budget journal refuses the reservation (over the cap), **When** the person confirms, **Then** nothing is
   sent and the refusal names the cap.

---

### User Story 2 - One key per session, a spend refusal stops the route (Priority: P1)

The route uses one key for its whole session and records that key's label (never the key) on every call. When the
provider refuses for spend or credit, the route stops: the refusal is recorded, later sends are refused with a named
reason, and no other key, provider, the CLI or offline is used in its place.

**Why this priority**: The key ring can roll over to the next key on its own; a Create or factory call must never move
to another key silently (eng-r8-p2).

**Independent Test**: Build the route over a chain with a key ring: refused. Make the mock refuse for spend: the call is
closed as spend refused, the next send is refused `route.api.stopped` and the mock sees no second call.

**Acceptance Scenarios**:

1. **Given** a provider chain that holds a multi-key ring, **When** the route is built, **Then** it is refused with
   `route.api.key_ring` (a pinned single key is required).
2. **Given** a mock that answers with a spend refusal, **When** Create is sent, **Then** the call record closes as
   `spend_refused`, the journal settles the reservation as spend refused, and the route reports itself stopped.
3. **Given** a stopped route, **When** the person confirms another Create, **Then** nothing is sent and the refusal is
   `route.api.stopped`, naming the recorded refusal; only choosing the Claude API again (a new session) clears it.

---

### User Story 3 - A crash leaves an uncertain record that is never resent (Priority: P1)

Before each send the route writes an open call record (uncertain). After the reply, failure or cancel it writes the
closing line. If the program stops between the two, the next start finds the open record, reports it, and never sends
it again.

**Why this priority**: No automatic resend of uncertain requests (CLAUDE.md) and the spend must stay accountable.

**Independent Test**: Write an open record without its closing line; start a new route on the same folder: it lists the
open call as uncertain and sends nothing.

**Acceptance Scenarios**:

1. **Given** a call record folder with an open line and no closing line, **When** a route opens that folder, **Then**
   it reports the call as uncertain (call number, time, model, key label) and sends nothing by itself.
2. **Given** a send that the mock fails, **When** it returns, **Then** the record closes as `failed` with the failure
   code, and no second request is made.
3. **Given** the person cancels during the send, **When** the send returns, **Then** the record closes as `cancelled`,
   the reservation stays held as uncertain, and nothing is resent.

---

### User Story 4 - CLI and API results are never pooled (Priority: P2)

Every call record carries its route (`api` or `cli`) as part of its arm label. Reading records from both routes as one
set is refused.

**Why this priority**: The routes differ in model access and cost; results are compared, never merged (factory proposal
FR-005).

**Independent Test**: Give the pooling check one API record and one CLI record: refused `gen.arms_mixed`. Give it two
API records with the same arm label: accepted.

**Acceptance Scenarios**:

1. **Given** records from the API route and the CLI route, **When** a report or index reads them together, **Then** it
   is refused `gen.arms_mixed`, naming both labels.
2. **Given** records whose arm labels agree, **When** they are read together, **Then** the check passes.

### Edge Cases

- No Claude key is stored, or the person has not connected the Claude API: the route is not available and names the
  reason; Create never falls back to another backend (MG-3660 shows the refusal).
- The model has no complete price: the worst case cannot be reserved, so nothing is sent (`route.api.unpriced`).
- No cost limit is set in the Provider Studio: the route is not available (`route.api.no_cap`).
- The record folder cannot be written: nothing is sent (`route.api.record_unwritable`); a send never happens without its
  open record.
- The reply is not usable (empty, cut off): the record closes as `ok` with the reply's usage; applying the reply is
  MG-3589's job and its refusal is recorded as the verb outcome.
- A rate limit (429): the call closes as `failed`; the route keeps working; nothing is resent (FR-014).
- A second Create while one is sending: refused `route.api.busy` (FR-015).
- The closing line cannot be written: reported as uncertain at the next scan (FR-016).
- Claude Code chosen but missing while the API is connected: the API is not used (FR-017).
- The mock provider: the route works with it and labels every record `mock: true`; a mock never counts as a real model.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer a verb route over its existing Claude API connection (entry point `studio_verb_api`).
  It is available while the person has chosen the Claude API as the AI and is removed when they choose something else.
- **FR-002**: The route MUST send the exact text the verb panel previewed as one user turn, with no tools and no system
  text added beyond what the CLI route sends (the same request shape).
- **FR-003**: Before any send the route MUST have, in this order: the person's consent for this song naming the model and
  the cap (asked once per song, asked again when the model or the cap changes); a reservation of the worst-case cost in
  the MG-1079 budget journal; an open (uncertain) call record. If any step fails, nothing is sent.
- **FR-004**: The send MUST go through the studio's existing API connection, so the TLS and host allowlist, the MG-179
  redaction, the request and token limits and the song's provider ledger apply unchanged.
- **FR-005**: The route MUST pin one key for its session and record the key's label on every call record; it MUST refuse
  a provider chain that holds a multi-key ring (`route.api.key_ring`). The key itself is never written anywhere.
- **FR-006**: A spend or credit refusal MUST stop the route: the call record closes as `spend_refused`, the journal
  settles it as spend refused, and every later send in the route session is refused `route.api.stopped` without contacting
  anything; the session ends when the person chooses the Claude API again or the studio restarts. No other key, provider, the CLI or offline is used in its place.
- **FR-007**: The route MUST send each request once. An uncertain request (cancelled, timed out, or with no answer) is
  never resent by the route; its reservation stays held until it is settled.
- **FR-008**: Each call MUST leave one record with: schema, call number, the route (`api`), the arm label, the sheet id
  (`create-v1` until MG-3654), the model, the key label, whether the provider is a mock, the request's SHA-256, the
  reservation id and worst-case amount, the open time; and on closing: the outcome (`ok`, `failed`, `cancelled`,
  `spend_refused`), the failure code, usage (input and output tokens), the charged cost when known and the provider's
  request id. No request or reply text and no key is in the record.
- **FR-009**: Opening a record folder MUST report every open record without a closing line as uncertain. The route never
  resends one.
- **FR-010**: The arm label MUST include the route. A pooling check over records MUST refuse records with different arm
  labels (`gen.arms_mixed`), so CLI and API records are never read as one set.
- **FR-011**: The route's label, shown beside the sentence, MUST name the Claude API, the model and the key label (for
  example "Claude API claude-opus-4-1 (key studio)"), and say "mock" for a mock provider.
- **FR-012**: The route's records, consent and journal MUST live in the studio's AI data folder under `claude-api/`,
  per project, never in the song's portable archive and never with a credential.
- **FR-013**: Tests MUST use only the scripted mock provider and make no outbound connection.
- **FR-014**: A spend refusal is a provider answer of the spend-limit kind (a billing, credit or usage-limit refusal, or
  the spend hard stop). A rate limit (429) is not a spend refusal: the call closes as `failed` with its code, the route
  does not stop, and nothing is retried or resent by itself. A local limit of the chain (requests, tokens) refuses
  before contact and settles the reservation as `not_sent`.
- **FR-015**: One call at a time per route: a send while another is running is refused `route.api.busy` and sends
  nothing.
- **FR-016**: If the closing line cannot be written, the outcome is still returned to the person, the record stays open
  and the next scan reports it as uncertain; it is never resent.
- **FR-017**: When the person has chosen Claude Code and it is not available, the verbs MUST NOT use the API route in its
  place, even when the Claude API is connected (no silent switch); MG-3660 shows the refusal.

### Key Entities

- **API route session**: one chosen period of the Claude API route; holds the pinned key label, the model, the cap, the
  stopped state.
- **Call record** (`mg.studio_api_call/1`): one open line before the send and one closing line after, per call.
- **Route consent** (`mg.studio_api_consent/1`): per project, the model and cap the person allowed, with the time.
- **Budget reservation**: one MG-1079 journal reservation per call, settled once.
- **Arm label**: `<route>/<sheet id>/<model>`; records with different labels never pool.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the API route chosen, a confirmed Create sends exactly one request and the reply is applied, in 100%
  of mock runs.
- **SC-002**: In every refusal case (no consent, declined consent, budget over cap, unpriced model, unwritable records,
  stopped route, key ring), zero requests reach the provider.
- **SC-003**: After a spend refusal, zero further requests reach any provider in that session.
- **SC-004**: Every call has an open record written before its send; a simulated crash leaves 1 open record that is
  reported and 0 resends.
- **SC-005**: A report over one CLI record and one API record is refused in 100% of tries.
- **SC-006**: Tests make zero outbound connections.

## Assumptions

- The studio's existing Claude API connection (its provider chain and spend safety) is the
  provider; the route adds the per-song consent, the journal reservation, the call record, the pin and the stop.
- The studio's Claude API connection uses one stored key; its label is the credential's name (`studio`). A chain built
  with a key ring (the `studio` CLI host) is refused rather than pinned, until MG-3656 needs a factory arm over a ring.
- The cap is the Provider Studio's per-session cost limit; the worst case is the studio's input-token estimate
  (characters / 2 rounded up, plus 16 per turn) plus the answer limit as output tokens, priced from the studio's price table.
- MG-3660 wires Create on the main text box to this route and shows its refusals; this feature provides the route.
