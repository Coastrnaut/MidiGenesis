# Feature Specification: MG-4314 A text for an AI is never cut silently

**Feature Branch**: `feat/mg-4314-never-cut-silently`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Today every message over 20,000 bytes loses its end after the person has seen it whole. The shortened request is
sent and paid for, and nobody is told. On every route to an AI the text must go out whole, or the request must be refused
before the send, with a named code and a plain message, with nothing booked and nothing sent.

## Words used here

- **Message**: one text of a request: the instructions, one turn of the conversation, or one answer of a tool.
- **Size**: the number of bytes of a message as it would go out, after private data was replaced. A letter such as é takes
  two bytes, an emoji four.
- **Limit**: the largest size one message may have on a route.
- **Route**: a way from an action of the person to an AI. The complete list is in [research.md](research.md).
- **Booked**: a reservation, a cost, a counted call or an open call record.
- **Refused before the send**: the request does not reach the provider, and nothing is booked.

## Clarifications

### Session 2026-12-23

The answers are documented defaults; the reasons and the rejected choices are in [research.md](research.md), section 4.

- Q: Does the limit stay at 20,000 bytes with a refusal, or does it rise? → A: It rises to 400,000 bytes, the highest limit of
  the Claude Code route.
- Q: Is the size counted before or after private data is replaced? → A: After, because that text goes out.
- Q: What happens to budgets that are kept outside the provider's own layers (roles, campaigns, repeats)? → A: They ask first
  whether the request would be refused, and reserve nothing if so.
- Q: Does the tool loop's own limit of 16,000 bytes for a tool answer change? → A: No byte that is sent changes; the loop's
  record gets the full size.
- Q: What does `studio critique s5a` do with a plan over its 48,000 bytes? → A: It refuses the plan, because its consent text
  promises at most this length.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A long song goes out whole (Priority: P1)

A person asks the AI for a change in the tab **AI verbs**, with the Claude API. The window shows the whole song and the rules
for the answer, 30,000 bytes. After **Send**, the AI gets all 30,000 bytes.

**Why this priority**: This is the fault as reported. The end of the song and the rules for the answer are lost, the answer
is useless, and the person pays.

**Independent Test**: Send a text of 30,000 bytes over the route with a provider that records what it gets, and compare it
with the text that was shown.

**Acceptance Scenarios**:

1. **Given** a text of 20,001 bytes that holds no private data, **When** the person sends it over any route of the list
   whose own limit is not smaller (a Composer role's first request: 8,192 bytes, FR-002), **Then** the provider gets exactly one
   request that holds the same 20,001 bytes.
2. **Given** a text whose size is exactly the limit and whose last letter takes more than one byte, **When** it is sent,
   **Then** it goes out unchanged, with its last letter.
3. **Given** the same action with a text of 20,000 bytes or less, **When** it is sent, **Then** the bytes that go out are the
   same as before this feature, except for the remark of FR-018 in a role's song summary.

---

### User Story 2 - A text that is too long is refused, free of charge (Priority: P1)

A person sends a text over the limit. The program says that the text is too long, how long it is, what the limit is, that
nothing was sent, and what the person can do. Nothing is booked.

**Why this priority**: Without the refusal, a higher limit only moves the fault to longer songs.

**Independent Test**: Send a text of one byte over the limit on each route. Count the requests at the provider and read what
was booked.

**Acceptance Scenarios**:

1. **Given** a text one byte over the limit, **When** the person sends it over any route of the list, **Then** the provider
   gets no request, no reservation, cost, counted call or open call record exists, and the result carries the route's code,
   or for a Composer role the role's own words (FR-002).
2. **Given** the same refusal with the code `privacy.text_too_long` or `batch.privacy_refused`, **When** the person reads the
   message, **Then** it names the size, the limit, that nothing was sent, and one thing to do. (Claude Code and
   `studio critique s5a` have their own message, FR-002.)
3. **Given** a tab **AI verbs** without consent for this song, **When** the text is over the limit, **Then** the refusal comes
   before the question for consent.
4. **Given** a text of more than 8 MiB, which the check for private data does not read, **When** it is sent, **Then** it is
   refused with the same code; it is not replaced by a remark and sent.

---

### User Story 3 - Later requests of one action follow the same rule (Priority: P2)

Some actions send more than one request: a tool answer goes back to the AI, or the AI is asked to repair its answer. These
later requests are not cut either.

**Why this priority**: The person does not see these requests, so a cut would be noticed even less.

**Independent Test**: Run a tool loop with a tool answer over the limit, and a repair with a long earlier answer. Count the
requests and compare the texts.

**Acceptance Scenarios**:

1. **Given** a tool answer over 20,000 bytes and under the limit, on a route that lets the answer through whole, **When** the
   next request goes out, **Then** it holds the whole answer.
2. **Given** a second request over the limit, **When** it would be sent, **Then** it is refused with
   `privacy.text_too_long`; the first request stays booked as it was, and the second adds nothing.
3. **Given** a tool answer over 16,000 bytes, which the tool loop shortens by its own rule and ends with "...", **When** the
   next request goes out, **Then** its bytes are the same as before this feature, and the record of the loop holds the full
   size of the answer.

---

### User Story 4 - The program and its pages tell the truth (Priority: P3)

The provider window, the payload view, the privacy summary and the public pages say that long texts are refused, not cut.

**Why this priority**: After the change, the old sentences would be wrong.

**Independent Test**: Read the texts after a refused and after an accepted send, and the public pages.

**Acceptance Scenarios**:

1. **Given** one accepted and one refused request to a model, **When** the person opens the provider window, **Then** the
   report says that one request was refused because its text was too long, and it does not speak of cut text.
2. **Given** a request over the limit, **When** the person looks at the payload view, **Then** it says that this request
   would be refused.
3. **Given** the public pages about privacy and about the AI composer, **When** a person reads them, **Then** they name the
   limit and the code, and no sentence says that a text is cut on the way to an AI without a remark.

### Edge Cases

- Replacing private data makes a text shorter or longer. The size after the replacement counts, because that is what goes out.
- The limit is one byte in the middle of a letter: the text is over the limit and is refused; no half letter goes out.
- Several messages of one request are over the limit: one refusal, which names the longest.
- Many messages, each under the limit: the request goes out; the AI's own limit for the whole request stays with the
  provider's answer and with the check for local servers that exists today.
- A run of several alternatives (Vary): the first refusal ends the action; no further request is tried.
- A stored plan or batch holds a text over the limit: refused at the start of the send, before a reservation.
- The refusal comes on a route that falls back to offline work: the fallback is announced with the code, as for other failures.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On every route of the list, each message of a request MUST go out with all bytes that are left after private
  data was replaced, or the whole request MUST be refused before the send.
- **FR-002**: The refusal MUST carry the code `privacy.text_too_long`, and its message MUST name the size, the limit, that
  nothing was sent, and one thing the person can do. Three routes have a code of their own, listed in
  [contracts/refusal.md](contracts/refusal.md): Claude Code (`cli.request_too_large`, R3) and the plan of
  `studio critique s5a` (`studio.critique.plan_too_long`, R12), each with its own message, and the batch of the provider
  window (`batch.privacy_refused`, R14), which gives the same message as `privacy.text_too_long`. A Composer role's own,
  smaller limit for its first request (8,192 bytes, R9 to R11) refuses before this one, with the role's own words, as before.
- **FR-003**: After this refusal the provider MUST have received no request, and nothing may be booked: no reservation, no
  cost, no counted call, no open call record.
- **FR-004**: The limit MUST be 400,000 bytes for one message on every route that had 20,000 bytes. Routes with a limit of
  their own keep it: Claude Code (400,000 bytes or less, as set by the person), the song factory (1,048,576 bytes), and
  `studio critique run` and `studio critique s5a` (51,698 bytes).
- **FR-005**: The limit MUST count bytes. A message of exactly the limit goes out; one more byte is refused.
- **FR-006**: A message that the check for private data cannot read because of its length (over 8 MiB) MUST be refused with
  the same code and never be replaced by a remark.
- **FR-007**: Requests of 20,000 bytes or less per message MUST go out byte for byte as before, except for the remark of
  FR-018. The bytes of the song factory
  and of approved plans MUST NOT change, and the stored payload hash MUST keep its meaning: the hash of the payload that the
  action made, before private data is replaced.
- **FR-008**: The tab **AI verbs** with the Claude API MUST check the size before it asks for consent, reserves money or opens
  a call record.
- **FR-009**: Every budget that reserves money, tokens or calls outside the provider's own layers (the shared budget of
  parallel roles, the output budget of a role, a campaign of stored briefs, a repeat after a failure) MUST check the size
  before the reservation. A count of calls or requests MUST NOT include the refused request.
- **FR-010**: The tool loop's own rule for long tool answers (16,000 bytes, then "...") MUST NOT change a byte that is sent.
  The record of the loop MUST hold the full size of each answer that was shortened, so that the cut is not silent there.
- **FR-011**: The person MUST see the refusal's message, not only its code, in the tab **AI verbs**, in **Compose with AI**,
  on the Create page, in the note of *Generate > Compose...*, and in **AI Regenerate**, **AI Vary** and **AI Revise**. The
  commands `studio critique run` and `studio critique s5a` MUST print code and reason, and the report of a Composer role MUST
  name the code. The refusal MUST NOT change the state of the AI connection that the window shows: the provider was not asked.
- **FR-012**: The report in the provider window MUST count the requests refused for this reason for each model, and MUST NOT
  say that text was cut.
- **FR-013**: The payload view and the privacy summary MUST state the limit and that a longer text is refused.
- **FR-014**: A refused request MUST NOT be linked in the audit to the reservation of an earlier request.
- **FR-015**: The consent wording, the usage guard and the network rules MUST NOT change.
- **FR-016**: The command `studio critique s5a` MUST refuse a plan over 48,000 bytes before the send, with the code
  `studio.critique.plan_too_long`, and write no file. Today it cuts the plan without a word. A plan of 48,000 bytes or less
  MUST go out as before.
- **FR-017**: The public pages that name the old behaviour MUST describe the new one: `docs/guides/privacy-security.md` (the
  layers of a request, the table of source facts, and after the next batch the part "Long texts are cut"),
  `docs/guides/ai-composer.md` (the layers of a request, privacy) and `docs/cli/README.md` (`studio critique s5a` and its
  exit codes).

- **FR-018**: The song summary for a role MUST say when it shortened the value of a constraint (over 120 bytes): beside the
  value stands its full size, `shortened_from_bytes`. The value itself stays as it was, and a value of 120 bytes or less has
  no such remark.

### Key Entities

- **Message**: a text with a place in the request (instructions, turn, tool answer) and a size.
- **Refusal**: a code, a message, the size and the limit. It is never retried by the program.
- **Send report**: for each route and model, the requests that were sent and the requests refused as too long.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every route of the list in research.md whose own limit is not smaller (a Composer role's first request: 8,192
  bytes, FR-002), a text of 20,001 bytes with letters of more than one byte arrives at
  the provider with no byte missing: 0 routes with a loss.
- **SC-002**: On every route of the list, a text one byte over the limit leads to 0 requests and 0 bookings.
- **SC-003**: With the old limit of 20,000 bytes put back, at least one test for each route class fails.
- **SC-004**: For texts of 20,000 bytes or less, and for the song factory's stored plans, 0 bytes of the requests differ from
  before, except for the remark of FR-018 in a role's song summary.
- **SC-005**: No public page and no text in the program says that a text for an AI is cut on the way without a remark.

## Assumptions

- 400,000 bytes is the limit that the Claude Code route has today, so both ways to Claude behave the same. The largest song
  chart known in the project's records is far below it.
- A longer text costs more. This needs no new question: the price is computed from the text that goes out, and the money
  limits hold as before.
- The tool loop's rule for long tool answers stays, because a change would alter what is sent. Whether the AI should be told
  the full size inside the text is an open decision for the owner of the prompts.
- Replacing private data after the text was shown is another matter (MG-4303, MG-4338) and stays as it is.
- A context that is limited on purpose and says so inside its text (notes of a role context, a limited song context) is not
  a silent cut and stays as it is. The one limit of such a context that did not say so, the value of a constraint, says so now
  (FR-018).
- A local server whose context length is unknown can shorten the text by itself. The program cannot see that. The existing
  check with a known context length stays.
- The next batch reaches main before this feature. Its public page describes the cut in more detail; those sentences are
  corrected when main is merged into this branch.
