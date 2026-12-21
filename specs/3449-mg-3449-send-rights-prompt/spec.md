# Feature Specification: Ask the person to confirm they may send imported or third-party tracks

**Feature Branch**: `feat/g-scope-checks` (spec folder `specs/3449-mg-3449-send-rights-prompt`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3449: Ask the person to confirm they may send imported or third-party tracks. Scope:
consent pipeline before provider send. AC-1: before imported or third-party material is sent to a provider, the person
confirms they may send it; the confirmation is recorded with the request and is separate from send consent. AC-2:
refusing stops the send with no outbound connection; a mock-provider test fails if imported material is sent without the
confirmation." Owner decision 2026-12-12 ~13:03 EST (RP-743 A), started under owner decision 323.

## Clarifications

### Session 2026-12-21

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Which part writes the confirmation record, the panel that asks or the route that sends? → A: The transport that
  sends writes it, in its route's per-song record folder, before it hands the request to the route (the Claude API
  transport after the route's consent answer; the Claude Code transport before its send preview opens). The record is
  the person's answer for that request, not a send: a call record exists only if the route then sends. The panel only
  asks and puts the answer on the request. The model-provider adapter (tests, local model) keeps no record folder: it checks the
  confirmation and writes nothing.
- Q: Is the person asked before or after the cloud consent question when both are needed? → A: Before: the panel asks
  the rights question when Send is pressed, before the route runs; the route then asks its own cloud consent question as
  today. A No to either ends the send with nothing sent; the two answers are recorded apart.
- Q: Does a Yes cover later sends of the same song? → A: No. A Yes covers one request (its text hash); every send of
  imported material asks again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Confirm before an imported song is sent (Priority: P1)

A person opens a MIDI file or a song text they did not make in MidiGenesis (an imported song) and asks the AI a
question about it, or asks it to change a section or the whole song. Before any of the song's notes leave the
computer, the studio asks a separate question: "This song was imported from a file. Do you have the right to send it
to <the AI named>?" The answer is No unless the person chooses Yes. Only after Yes is the request sent, and the
confirmation is written down with that request.

**Why this priority**: it is the whole promise of the feature: imported or third-party material is never sent without
the person saying they may send it.

**Independent Test**: with a scripted mock provider and a song whose source is `smf-import`, prepare an Ask request,
answer Yes to the rights question and send. One provider call happens, and one confirmation line exists that names the
request's text hash, the song's score hash, the origin and the statement version.

**Acceptance Scenarios**:

1. **Given** an imported song and a connected AI route, **When** the person presses Send on an Ask, Section edit or
   Global change request, **Then** the rights question is shown before anything is sent, separately from the route's
   cloud consent question.
2. **Given** the rights question is shown and cloud consent is given, **When** the person answers Yes, **Then** exactly
   one send happens and one confirmation record is written, before the send, beside that route's call records.
3. **Given** a song made in MidiGenesis (no import source), **When** the person sends any verb, **Then** no rights
   question is shown, no confirmation record is written, and the request text and call records are byte-identical to
   those written before this feature.

---

### User Story 2 - Refusing stops the send (Priority: P1)

The person answers No (or closes the question). Nothing is sent, no connection is opened, and the panel says the
request was not sent because the rights were not confirmed. Nothing is resent later by itself.

**Why this priority**: refusal must be safe; it is the second half of the acceptance.

**Independent Test**: with the scripted mock provider, an imported song and a rights runner that answers No, the send
returns `send.rights_declined`, the provider records zero calls and no confirmation line is written.

**Acceptance Scenarios**:

1. **Given** the rights question is shown, **When** the person answers No or closes it, **Then** the outcome is refused
   with `send.rights_declined`, the provider was not called and no call record was opened.
2. **Given** a refused send, **When** the person does nothing further, **Then** nothing is sent again; a new send needs a
   new Send press and a new answer.

---

### User Story 3 - Every route refuses an unconfirmed imported request (Priority: P2)

Any path that sends a prepared verb request (the Claude API route, the Claude Code CLI route and the plain model-provider
adapter used by tests and the local model) checks the request itself: an imported request that carries no confirmation
is refused with `send.rights_unconfirmed` before any provider call. This guards against a caller that forgets to ask.

**Why this priority**: defence in depth; the acceptance names a mock-provider test that fails if imported material is
sent without the confirmation.

**Independent Test**: build an imported request with no confirmation and give it to each transport with a mock
provider: each returns `send.rights_unconfirmed` and the mock records zero calls. Planting the check out makes the test
fail.

**Acceptance Scenarios**:

1. **Given** an imported request with no confirmation, **When** any transport's send is called, **Then** it refuses with
   `send.rights_unconfirmed` and the provider is not called.
2. **Given** an imported request whose confirmation names a different request text hash, **When** it is sent, **Then**
   it is refused the same way (a confirmation covers only the request it was given for).

### Edge Cases

- The song was imported and then edited in MidiGenesis: it is still imported material (the import source stays in the
  song's metadata), so the question is asked.
- The person marked the imported song's rights as owned and shareable for studies (`source.rights`): the question is
  still asked for each send; the study marking is not a send confirmation.
- Create sends no song notes (only the sentence and the brief): no question.
- The confirmation record cannot be written (disk full, folder read-only): the send is refused with
  `send.rights_record_failed` and nothing is sent.
- The panel is busy (a send is running) or has no prepared request: Send is not available, so no question is shown. A
  route that is stopped refuses after the question with its own existing code; nothing is sent and the route writes no
  confirmation record (the record is written only once the transport check passed, FR-004).
- The rights question is answered Yes but the route's cloud consent question is then declined, or the Claude Code
  preview is closed: nothing is sent and no call record is opened; on the Claude API route no confirmation record is
  written either (it is written after consent); on the Claude Code route the confirmation record stays, naming the
  answer only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST classify the material of a verb request from the song it reads: a song whose import
  source is a MIDI file (`smf-import`) or a song text (`song-text-import`) is imported material; every other song, and a
  request with no song (Create), is the person's own material. The classification is made when the request is prepared,
  never chosen by the caller.
- **FR-002**: Before an imported request is sent, the studio MUST ask the person, once per send, whether they have the
  right to send this imported material to the named AI. The question names the song, the AI route and that the song was
  imported. Its default answer is No; closing it counts as No.
- **FR-003**: The rights question MUST be separate from the cloud consent question: answering one never answers the
  other, and the consent record is unchanged by it.
- **FR-004**: On Yes, the transport that sends MUST write one confirmation record (schema `mg.send_rights/1`) before it
  hands the request to its route, in the same per-song folder as the route's call records, holding: the request text sha256, the song's score hash, the origin
  (`smf-import` or `song-text-import`), the statement version, the route label and the time. It holds no song notes, no
  request text and no key.
- **FR-005**: On No, the send MUST be refused with `send.rights_declined`; no provider call and no call record happen.
- **FR-006**: Every verb transport (Claude API, Claude Code CLI, model-provider adapter) MUST refuse an imported request
  whose confirmation is missing or names a different request text hash with `send.rights_unconfirmed`, before any
  provider call.
- **FR-007**: If the confirmation record cannot be written, the send MUST be refused with `send.rights_record_failed`
  and nothing is sent.
- **FR-008**: The system MUST NOT resend a refused or failed request by itself and MUST NOT switch to another route,
  provider or offline in its place.
- **FR-009**: For own material, the request text, the call records and the consent records MUST stay byte-identical to
  those written before this feature.
- **FR-010**: The rights question MUST be reachable from the keyboard (Yes and No buttons, Escape for No) and carry an
  accessible name; it adds no new Alt shortcut.

### Key Entities

- **Material origin**: own, or imported with its import source (`smf-import`, `song-text-import`).
- **Send rights confirmation**: the person's Yes for one request: request text hash, score hash, origin, statement
  version, route label, time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the automated tests, 0 imported requests reach a mock provider without a matching confirmation, over
  every transport (3 of 3 refuse).
- **SC-002**: 100% of Yes answers that reach a provider call leave exactly one confirmation record written before that call; 100% of No
  answers leave zero records and zero provider calls.
- **SC-003**: Own-material requests: request text and call record bytes unchanged in the existing route tests (0 changed
  goldens).
- **SC-004**: Planting the transport check out, or the question out, makes the named tests fail.

## Assumptions

- "Imported or third-party material" means a song read from a file, as marked by the existing import source metadata
  (MG-1060). Motifs or tracks merged from other files are not separately marked today; they are out of scope until a
  marker exists.
- Asking once per send (not once per song) is the conservative reading of "no silent default"; a later feature may
  remember a confirmation per song with an owner decision.
- The factory batch route sends briefs and created songs only, never imported songs; it is out of scope.
- Tests use scripted mock providers only; no real model, key or network.
